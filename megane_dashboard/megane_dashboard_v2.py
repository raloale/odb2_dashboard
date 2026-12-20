"""Renault Megane II OBD-II dashboard, ELM327 Bluetooth SPP, Windows 11.
Dependencies: pip install PySide6 pyqtgraph pyserial
"""
import sys, time, csv, re
from datetime import datetime
from collections import deque
from pathlib import Path

import serial
from serial.tools import list_ports
from PySide6.QtCore import Qt, QObject, QThread, Signal, Slot, QTimer, QRectF
from PySide6.QtGui import QColor, QPainter, QPen, QFont
from PySide6.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout,
    QHBoxLayout, QGridLayout, QLabel, QPushButton, QComboBox, QSpinBox,
    QCheckBox, QFileDialog, QMessageBox, QFrame, QTabWidget, QPlainTextEdit,
    QSizePolicy)
import pyqtgraph as pg

SENSORS = {
    'rpm': ('010C', 'RPM', 'rpm', 0, 6000),
    'speed': ('010D', 'Velocidad', 'km/h', 0, 220),
    'coolant': ('0105', 'Refrigerante', '°C', -40, 215),
    'map': ('010B', 'Presión MAP', 'kPa', 0, 255),
    'intake': ('010F', 'Temp. admisión', '°C', -40, 215),
    'load': ('0104', 'Carga motor', '%', 0, 100),
    'maf': ('0110', 'Caudal MAF', 'g/s', 0, 300),
    'rail': ('0123', 'Presión rail', 'bar', 0, 2500),
    'mil': ('0101', 'MIL (encendida=1)', '', 0, 1),
    'dtc_count': ('0101', 'Número DTC', '', 0, 127),
    'mil_distance': ('0121', 'Distancia con MIL', 'km', 0, 65535),
    'adapter_voltage': ('ATRV', 'Tensión ELM', 'V', 0, 30),
}


def decode_dtc_count(text):
    for line in text.upper().splitlines():
        compact = re.sub('[^0-9A-F]', '', line)
        pos = compact.find('4101')
        if pos >= 0 and len(compact) >= pos+6:
            try: return float(int(compact[pos+4:pos+6],16) & 0x7F)
            except ValueError: pass
    return None


def decode(pid, text):
    """Return value or None. ELM may output compact hex or spaced hex."""
    if any(x in text.upper() for x in ('NO DATA', 'UNABLE TO CONNECT', 'STOPPED', 'ERROR', '?')):
        return None
    if pid == 'ATRV':
        m = re.search(r'(?<![\d.])([0-9]{1,2}(?:\.[0-9]+)?)\s*V', text, re.I)
        return float(m.group(1)) if m else None
    clean = text.upper().replace('SEARCHING...', '')
    # Parse each line independently, supporting both 410C0C7C and 41 0C 0C 7C.
    for line in clean.splitlines():
        compact = re.sub(r'[^0-9A-F]', '', line)
        marker = '41' + pid[-2:]
        at = compact.find(marker)
        if at < 0:
            continue
        payload = compact[at + 4:]
        try:
            a = int(payload[:2], 16)
            b = int(payload[2:4], 16) if len(payload) >= 4 else None
            if pid == '010C' and b is not None: return (256*a+b)/4
            if pid == '010D': return float(a)
            if pid in ('0105', '010F'): return float(a-40)
            if pid == '010B': return float(a)
            if pid == '0104': return a*100/255
            if pid == '0110' and b is not None: return (256*a+b)/100
            if pid == '0123' and b is not None: return (256*a+b)/10  # kPa to bar
            if pid == '0121' and b is not None: return float(256*a+b)
            if pid == '0101': return float((a & 0x80) != 0)
            if pid == '0142' and b is not None: return (256*a+b)/1000
        except (ValueError, IndexError):
            pass
    return None


class ElmWorker(QObject):
    reading = Signal(str, object, float)
    status = Signal(str)
    raw = Signal(str)
    finished = Signal()

    def __init__(self, port, baud):
        super().__init__()
        self.port, self.baud = port, baud
        self.running = True

    def stop(self):
        self.running = False

    def command(self, ser, cmd, timeout=2.5):
        ser.reset_input_buffer()
        ser.write((cmd+'\r').encode('ascii'))
        ser.flush()
        data = bytearray()
        deadline = time.monotonic()+timeout
        while self.running and time.monotonic() < deadline:
            chunk = ser.read(64)
            if chunk:
                data.extend(chunk)
                if b'>' in data: break
        text = data.decode('ascii', errors='replace')
        self.raw.emit(f'> {cmd}\n{text.strip()}')
        if b'>' not in data:
            raise TimeoutError(f'Sin prompt ELM en {cmd}')
        return text

    @Slot()
    def run(self):
        try:
            self.status.emit(f'Conectando {self.port}...')
            with serial.Serial(self.port, self.baud, timeout=0.15, write_timeout=2) as ser:
                time.sleep(0.5)
                ser.write(b'\r'); ser.flush()
                time.sleep(0.3); ser.reset_input_buffer()
                for cmd in ('ATZ', 'ATE0', 'ATL0', 'ATS0', 'ATH0', 'ATSP6'):
                    self.command(ser, cmd, 6 if cmd == 'ATZ' else 3)
                protocol = self.command(ser, 'ATDPN')
                self.status.emit(f'Conectado: {self.port} · CAN {protocol.strip().replace(chr(62), "")}')
                # Round-robin polling; slow ELM clones may not sustain requested refresh rates.
                order = ['rpm', 'speed', 'map', 'maf', 'rpm', 'rail',
                         'coolant', 'intake', 'load', 'adapter_voltage', 'mil', 'mil_distance']
                errors = 0
                while self.running:
                    for key in order:
                        if not self.running: break
                        pid = SENSORS[key][0]
                        try:
                            response = self.command(ser, pid, 3.5)
                            val = decode(pid, response)
                            ts = time.time()
                            self.reading.emit(key, val, ts)
                            if key == 'mil':
                                count = decode_dtc_count(response)
                                self.reading.emit('dtc_count', count, ts)
                            errors = 0
                        except (TimeoutError, serial.SerialException) as exc:
                            errors += 1
                            self.status.emit(f'Error de comunicación: {exc}')
                            self.reading.emit(key, None, time.time())
                            if errors >= 3: raise
                        time.sleep(0.04)
        except Exception as exc:
            self.status.emit(f'Desconectado / error: {exc}')
        finally:
            self.finished.emit()


class Gauge(QWidget):
    def __init__(self, title, unit, maximum, parent=None):
        super().__init__(parent)
        self.title, self.unit, self.maximum = title, unit, maximum
        self.value = None
        self.setMinimumSize(205, 200)
        self.setSizePolicy(QSizePolicy.Policy.Expanding, QSizePolicy.Policy.Expanding)

    def set_value(self, value):
        self.value = value
        self.update()

    def paintEvent(self, event):
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        s = min(self.width(), self.height())
        p.translate(self.width()/2, self.height()/2+10)
        radius = s*0.39
        arc = QRectF(-radius, -radius, radius*2, radius*2)
        pen = QPen(QColor('#344356'), 13, Qt.PenStyle.SolidLine, Qt.PenCapStyle.RoundCap)
        p.setPen(pen)
        p.drawArc(arc, 225*16, -270*16)
        if self.value is not None:
            frac = min(1, max(0, self.value/self.maximum))
            pen.setColor(QColor('#39c6df'))
            p.setPen(pen)
            p.drawArc(arc, 225*16, int(-270*frac*16))
        p.setPen(QColor('#dceaf6'))
        p.setFont(QFont('Segoe UI', max(10, int(s*.065)), QFont.Weight.Bold))
        p.drawText(QRectF(-s*.45,-s*.33,s*.9,s*.17), Qt.AlignmentFlag.AlignCenter, self.title)
        p.setFont(QFont('Segoe UI', max(19, int(s*.15)), QFont.Weight.Bold))
        val = 'N/D' if self.value is None else f'{self.value:.0f}'
        p.drawText(QRectF(-s*.45,-s*.12,s*.9,s*.27), Qt.AlignmentFlag.AlignCenter, val)
        p.setFont(QFont('Segoe UI', max(10,int(s*.06))))
        p.setPen(QColor('#8ba3ba'))
        p.drawText(QRectF(-s*.45,s*.13,s*.9,s*.15), Qt.AlignmentFlag.AlignCenter, self.unit)
        p.end()


class ValueCard(QFrame):
    def __init__(self, title, unit):
        super().__init__()
        self.setObjectName('card')
        lay = QVBoxLayout(self)
        name = QLabel(title); name.setObjectName('cardTitle')
        self.value = QLabel('N/D'); self.value.setObjectName('cardValue')
        lay.addWidget(name); lay.addWidget(self.value)
        self.unit = unit

    def set_value(self, v):
        self.value.setText('N/D' if v is None else f'{v:.1f} {self.unit}')


class MainWindow(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle('Mégane II · OBD-II Dashboard · ELM327')
        self.resize(1120, 790)
        self.thread = None; self.worker = None
        self.values = {k: None for k in SENSORS}
        self.history = {k: deque(maxlen=450) for k in ('rpm', 'speed', 'map', 'coolant', 'maf', 'rail', 'load')}
        self.csv_file = None; self.csv_writer = None
        self.setStyleSheet('''
          QMainWindow, QWidget {background:#121c29; color:#e2eaf3; font-family:Segoe UI; font-size:12px;}
          QFrame#card {background:#1c2a3b; border:1px solid #33475e; border-radius:10px;}
          QLabel#cardTitle {color:#9ab1c7; font-size:13px;}
          QLabel#cardValue {font-size:22px; font-weight:bold; color:#65d9ef;}
          QPushButton {background:#245b79; border:0; border-radius:5px; padding:8px 13px; font-weight:bold;}
          QPushButton:hover {background:#317da3;} QPushButton:disabled {background:#384453;color:#9ca7b3;}
          QComboBox, QSpinBox {background:#23354a; border:1px solid #4c647e; border-radius:4px; padding:5px;}
          QTabWidget::pane {border:1px solid #34465b;} QTabBar::tab {background:#23354a;padding:8px 14px;}
          QTabBar::tab:selected {background:#34637e;} QPlainTextEdit {background:#101925;}
        ''')
        root = QWidget(); self.setCentralWidget(root)
        outer = QVBoxLayout(root)
        controls = QHBoxLayout()
        controls.addWidget(QLabel('Puerto:'))
        self.ports = QComboBox(); self.ports.setEditable(True); self.refresh_ports()
        controls.addWidget(self.ports)
        refresh = QPushButton('Actualizar puertos'); refresh.clicked.connect(self.refresh_ports)
        controls.addWidget(refresh)
        controls.addWidget(QLabel('Baudios:'))
        self.baud = QComboBox(); self.baud.addItems(['38400','9600','115200']); controls.addWidget(self.baud)
        self.connect_btn = QPushButton('Conectar'); self.connect_btn.clicked.connect(self.toggle_connection)
        controls.addWidget(self.connect_btn)
        self.record_btn = QPushButton('Iniciar CSV'); self.record_btn.clicked.connect(self.toggle_record)
        controls.addWidget(self.record_btn)
        outer.addLayout(controls)
        self.status_label = QLabel('Desconectado · En espera')
        self.status_label.setStyleSheet('color:#80c9d8;padding:4px;')
        outer.addWidget(self.status_label)
        tabs = QTabWidget(); outer.addWidget(tabs, 1)
        dashboard = QWidget(); tabs.addTab(dashboard, 'Instrumentación')
        dash_lay = QVBoxLayout(dashboard)
        gauges = QHBoxLayout()
        self.rpm_gauge = Gauge('REVOLUCIONES', 'rpm', 6000)
        self.speed_gauge = Gauge('VELOCIDAD', 'km/h', 220)
        gauges.addWidget(self.rpm_gauge); gauges.addWidget(self.speed_gauge)
        dash_lay.addLayout(gauges, 2)
        cards = QGridLayout()
        self.cards = {}
        for i, key in enumerate(('coolant','map','intake','load','maf','rail','adapter_voltage','mil','dtc_count','mil_distance')):
            title, unit = SENSORS[key][1:3]
            card = ValueCard(title, unit); self.cards[key] = card
            cards.addWidget(card, i//5, i%5)
        dash_lay.addLayout(cards, 1)
        pg.setConfigOptions(antialias=True, background='#172335', foreground='#b8cbdc')
        self.plots = {}
        plots_lay = QGridLayout()
        for i, key in enumerate(('rpm','speed','map','coolant')):
            plot = pg.PlotWidget(title=SENSORS[key][1])
            plot.showGrid(x=True, y=True, alpha=.25)
            plot.setLabel('bottom', 'Tiempo', units='s')
            plot.setLabel('left', SENSORS[key][2])
            curve = plot.plot(pen=pg.mkPen(['#39c6df','#ffc66d','#80d8a0','#df91ef'][i], width=2))
            self.plots[key] = curve
            plots_lay.addWidget(plot, i//2, i%2)
        dash_lay.addLayout(plots_lay, 3)
        # Detailed plots: injection and intake, including synchronized relationships.
        detail = QWidget(); tabs.addTab(detail, 'Inyección y admisión')
        detail_layout = QGridLayout(detail)
        self.detail_plots = {}
        for i, (key, title) in enumerate((('rail', 'Presión rail'), ('maf', 'Caudal MAF'),
                                           ('load', 'Carga motor'))):
            plot = pg.PlotWidget(title=title)
            plot.showGrid(x=True, y=True, alpha=.25)
            plot.setLabel('bottom', 'Tiempo', units='s')
            plot.setLabel('left', SENSORS[key][2])
            self.detail_plots[key] = plot.plot(pen=pg.mkPen('#ffc66d', width=2))
            detail_layout.addWidget(plot, i//2, i%2)
        self.scatter = {}
        for i, (xkey, ykey, label) in enumerate((('rpm','rail','RPM / rail'),
                ('rpm','maf','RPM / MAF'), ('map','maf','MAP / MAF'))):
            plot = pg.PlotWidget(title=label)
            plot.showGrid(x=True, y=True, alpha=.25)
            plot.setLabel('bottom', SENSORS[xkey][1], units=SENSORS[xkey][2])
            plot.setLabel('left', SENSORS[ykey][1], units=SENSORS[ykey][2])
            item = pg.ScatterPlotItem(size=5, brush=pg.mkBrush('#48c6dd'), pen=None)
            plot.addItem(item)
            self.scatter[(xkey,ykey)] = item
            detail_layout.addWidget(plot, 2+i//2, i%2)
        diagnostic = QWidget(); tabs.addTab(diagnostic, 'Diagnóstico ELM')
        dlay = QVBoxLayout(diagnostic)
        dlay.addWidget(QLabel('Comandos y respuestas del ELM327 (máximo 500 líneas)'))
        self.log = QPlainTextEdit(); self.log.setReadOnly(True); self.log.document().setMaximumBlockCount(500)
        dlay.addWidget(self.log)
        self.timer = QTimer(self); self.timer.timeout.connect(self.refresh_plots); self.timer.start(400)
        self.refresh_ports()

    def refresh_ports(self):
        old = self.ports.currentText() if hasattr(self, 'ports') else 'COM6'
        self.ports.clear()
        names = [p.device for p in list_ports.comports()]
        self.ports.addItems(names)
        self.ports.setCurrentText(old if old else 'COM6')

    def toggle_connection(self):
        if self.worker is not None:
            self.worker.stop()
            self.connect_btn.setEnabled(False)
            self.status_label.setText('Desconectando...')
            return
        port = self.ports.currentText().strip()
        if not port:
            QMessageBox.warning(self, 'Puerto', 'Selecciona un puerto COM.'); return
        self.thread = QThread(self)
        self.worker = ElmWorker(port, int(self.baud.currentText()))
        self.worker.moveToThread(self.thread)
        self.thread.started.connect(self.worker.run)
        self.worker.reading.connect(self.on_reading)
        self.worker.status.connect(self.status_label.setText)
        self.worker.raw.connect(self.log.appendPlainText)
        self.worker.finished.connect(self.thread.quit)
        self.worker.finished.connect(self.worker.deleteLater)
        self.thread.finished.connect(self.thread.deleteLater)
        self.thread.finished.connect(self.on_disconnected)
        self.connect_btn.setText('Desconectar')
        self.ports.setEnabled(False); self.baud.setEnabled(False)
        self.thread.start()

    @Slot()
    def on_disconnected(self):
        self.worker = None; self.thread = None
        self.connect_btn.setEnabled(True); self.connect_btn.setText('Conectar')
        self.ports.setEnabled(True); self.baud.setEnabled(True)
        for key in self.values: self.values[key] = None
        self.rpm_gauge.set_value(None); self.speed_gauge.set_value(None)
        for card in self.cards.values(): card.set_value(None)

    @Slot(str, object, float)
    def on_reading(self, key, value, timestamp):
        self.values[key] = value
        if key == 'rpm': self.rpm_gauge.set_value(value)
        if key == 'speed': self.speed_gauge.set_value(value)
        if key in self.cards: self.cards[key].set_value(value)
        if key in self.history and value is not None:
            self.history[key].append((timestamp, value))
        if self.csv_writer:
            row = [datetime.fromtimestamp(timestamp).isoformat(timespec='milliseconds'), key,
                   '' if value is None else round(value, 3), SENSORS[key][2]]
            try:
                self.csv_writer.writerow(row)
                self.csv_file.flush()
            except OSError as exc:
                self.stop_record()
                QMessageBox.warning(self, 'CSV', str(exc))

    def refresh_plots(self):
        now = time.time()
        for key, curve in self.plots.items():
            points = [(t,v) for t,v in self.history[key] if now-t < 120]
            curve.setData([t-now for t,v in points], [v for t,v in points])
        for key, curve in self.detail_plots.items():
            points = [(t,v) for t,v in self.history[key] if now-t < 120]
            curve.setData([t-now for t,v in points], [v for t,v in points])
        # Pair nearest previous value within 2 s; no artificial interpolation.
        for (xkey,ykey), item in self.scatter.items():
            xs = list(self.history[xkey]); ys = list(self.history[ykey]); pairs=[]
            ix = 0
            for ty,vy in ys:
                while ix+1 < len(xs) and xs[ix+1][0] <= ty: ix += 1
                if xs and abs(xs[ix][0]-ty) <= 2 and now-ty < 120:
                    pairs.append((xs[ix][1],vy))
            item.setData([a for a,b in pairs], [b for a,b in pairs])

    def toggle_record(self):
        if self.csv_file: self.stop_record(); return
        name = f'megane_obd_{datetime.now():%Y%m%d_%H%M%S}.csv'
        path, _ = QFileDialog.getSaveFileName(self, 'Guardar registro', str(Path.home()/name), 'CSV (*.csv)')
        if not path: return
        try:
            self.csv_file = open(path, 'w', newline='', encoding='utf-8-sig')
            self.csv_writer = csv.writer(self.csv_file)
            self.csv_writer.writerow(['timestamp','sensor','value','unit'])
            self.record_btn.setText('Detener CSV')
        except OSError as exc:
            self.csv_file = None
            QMessageBox.warning(self, 'CSV', str(exc))

    def stop_record(self):
        if self.csv_file: self.csv_file.close()
        self.csv_file = None; self.csv_writer = None
        self.record_btn.setText('Iniciar CSV')

    def closeEvent(self, event):
        self.stop_record()
        if self.worker:
            self.worker.stop()
            if self.thread and not self.thread.wait(6500):
                event.ignore()
                self.status_label.setText('Esperando cierre del puerto serie...')
                return
        event.accept()


def main():
    app = QApplication(sys.argv)
    w = MainWindow(); w.show()
    sys.exit(app.exec())

if __name__ == '__main__':
    main()
