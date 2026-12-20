"""Detecta PIDs SAE J1979 Modo 01 soportados por ELM327 en Windows.
Uso: python detect_pids_elm327.py --port COM6 --baud 38400
No altera configuraciones de la ECU; solo envía consultas de lectura.
"""
import argparse
import csv
import json
import re
import time
from datetime import datetime
from pathlib import Path

import serial

NAMES = {
  0x01:'Estado MIL y DTC',0x03:'Estado sistema combustible',0x04:'Carga calculada',
  0x05:'Temperatura refrigerante',0x06:'Ajuste combustible corto banco 1',
  0x07:'Ajuste combustible largo banco 1',0x0A:'Presión combustible',
  0x0B:'Presión MAP',0x0C:'RPM',0x0D:'Velocidad',0x0E:'Avance encendido',
  0x0F:'Temperatura admisión',0x10:'Caudal MAF',0x11:'Posición acelerador',
  0x1C:'Estándar OBD',0x1F:'Tiempo desde arranque',0x21:'Distancia con MIL',
  0x22:'Presión rail relativa',0x23:'Presión rail absoluta',
  0x2C:'EGR comandada',0x2D:'Error EGR',0x2F:'Nivel combustible',
  0x31:'Distancia desde borrado DTC',0x33:'Presión barométrica',
  0x42:'Tensión módulo ECU',0x45:'Acelerador relativo',
  0x5C:'Temperatura aceite',0x5E:'Caudal combustible',
}


def send(ser, cmd, timeout=5):
    ser.reset_input_buffer()
    ser.write((cmd+'\r').encode('ascii'))
    ser.flush()
    data=bytearray()
    deadline=time.monotonic()+timeout
    while time.monotonic()<deadline:
        chunk=ser.read(128)
        if chunk:
            data.extend(chunk)
            if b'>' in data: break
    if b'>' not in data:
        raise TimeoutError(f'Sin prompt tras {cmd}: {data!r}')
    text=data.decode('ascii',errors='replace')
    print(f'{cmd:>5} -> {text.strip()!r}')
    return text


def extract_bitmaps(text, base):
    """Extrae respuestas 41 XX A B C D, con o sin espacios y cabeceras.
    Si hay múltiples ECU, combina bits por OR para obtener unión; no identifica ECU.
    """
    marker=f'41{base:02X}'
    bitmaps=[]
    for line in text.upper().splitlines():
        if any(x in line for x in ('NO DATA','ERROR','STOPPED','UNABLE','SEARCHING')):
            continue
        compact=re.sub('[^0-9A-F]','',line)
        start=compact.find(marker)
        if start<0: continue
        payload=compact[start+4:start+12]
        if len(payload)==8:
            try: bitmaps.append(int(payload,16))
            except ValueError: pass
    return bitmaps


def main():
    ap=argparse.ArgumentParser(description='Detectar PIDs OBD-II soportados con ELM327')
    ap.add_argument('--port',default='COM6')
    ap.add_argument('--baud',type=int,default=38400)
    ap.add_argument('--out',default='pids_detectados')
    args=ap.parse_args()
    supported=set()
    responses={}
    report={'timestamp':datetime.now().isoformat(timespec='seconds'),
            'port':args.port,'baud':args.baud,'protocol':None,
            'queries':{},'supported_pids':[],'warnings':[]}
    try:
        with serial.Serial(args.port,args.baud,timeout=0.2,write_timeout=3) as ser:
            time.sleep(0.5)
            ser.write(b'\r'); ser.flush(); time.sleep(0.4); ser.reset_input_buffer()
            for cmd in ('ATZ','ATE0','ATL0','ATS0','ATH0','ATSP6'):
                r=send(ser,cmd,8 if cmd=='ATZ' else 4)
                if cmd=='ATSP6' and 'OK' not in r.upper():
                    raise RuntimeError('El ELM no aceptó ATSP6')
            report['protocol']=send(ser,'ATDPN').replace('>','').strip()
            print('\nDetectando mapas de disponibilidad...')
            for base in range(0,0xE1,0x20):
                cmd=f'01{base:02X}'
                raw=send(ser,cmd,8)
                maps=extract_bitmaps(raw,base)
                report['queries'][cmd]={'raw':raw.strip(),'bitmaps':[f'{v:08X}' for v in maps]}
                if not maps:
                    report['warnings'].append(f'{cmd}: no se recibió mapa válido')
                    print(f'  Sin mapa válido para {cmd}. Se detiene la exploración.')
                    break
                bitmap=0
                for m in maps: bitmap |= m
                found=[base+bit+1 for bit in range(32) if bitmap & (1 << (31-bit))]
                supported.update(found)
                print(f'  PIDs del bloque: {", ".join(f"{x:02X}" for x in found)}')
                # El último bit indica soporte del siguiente mapa.
                if base+0x20 not in supported:
                    print('  La ECU no anuncia más bloques de PIDs.')
                    break
    except (serial.SerialException,TimeoutError,RuntimeError) as exc:
        print(f'ERROR: {exc}')
        report['warnings'].append(str(exc))
    report['supported_pids']=[{'pid':f'{pid:02X}','request':f'01{pid:02X}',
                                'name':NAMES.get(pid,'PID estándar (consultar definición)')}
                               for pid in sorted(supported)]
    stem=Path(args.out)
    jsonpath=stem.with_suffix('.json'); csvpath=stem.with_suffix('.csv')
    jsonpath.write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
    with csvpath.open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.DictWriter(f,fieldnames=['pid','request','name'])
        writer.writeheader();writer.writerows(report['supported_pids'])
    print(f'\nPIDs anunciados: {len(supported)}')
    print(f'Informe: {jsonpath} y {csvpath}')
    if not supported: print('No se ha confirmado ningún PID. Revisa las respuestas y conexión.')

if __name__=='__main__': main()
