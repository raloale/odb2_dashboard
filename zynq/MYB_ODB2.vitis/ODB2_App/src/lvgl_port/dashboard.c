#include "dashboard.h"
#include <stdint.h>

#define SPEED_MAX 220
#define RPM_MAX 6000

typedef struct {
    lv_obj_t *arc;
    lv_obj_t *value_label;
    lv_obj_t *needle;
    lv_point_precise_t needle_pts[2];
} gauge_t;

typedef struct {
    uint32_t background;
    uint32_t track;
    uint32_t accent;
    uint32_t text;
    uint32_t value;
} gauge_colors_t;

static gauge_t speed_gauge;
static gauge_t rpm_gauge;
static const gauge_colors_t speed_colors = {
    0x071522, 0x294157, 0x29B6F6, 0xA8BCD1, 0xFFFFFF
};
static const gauge_colors_t rpm_colors = {
    0x1B1026, 0x4C345C, 0xD780FF, 0xD8B9E6, 0xF9E8FF
};
static const lv_point_precise_t tips[23] = {
    {69, 171},
    {59, 159},
    {53, 145},
    {49, 130},
    {48, 115},
    {51, 100},
    {57, 85},
    {66, 73},
    {77, 62},
    {90, 55},
    {105, 50},
    {120, 48},
    {135, 50},
    {150, 55},
    {163, 62},
    {174, 73},
    {183, 85},
    {189, 100},
    {192, 115},
    {191, 130},
    {187, 145},
    {181, 159},
    {171, 171}
};
static void put_text(lv_obj_t *obj, const char *text, int x, int y, const lv_font_t *font, uint32_t rgb)
{
    lv_label_set_text(obj, text);
    lv_obj_set_style_text_font(obj, font, 0);
    lv_obj_set_style_text_color(obj, lv_color_hex(rgb), 0);
    lv_obj_align(obj, LV_ALIGN_CENTER, x, y);
}
static void gauge_set(gauge_t *gauge, uint16_t value, uint16_t maximum,
                      bool valid, uint32_t rgb)
{
    if(!gauge->arc) return;
    if(!valid) {
        lv_label_set_text(gauge->value_label, "--");
        return;
    }
    if(value > maximum) value = maximum;
    lv_arc_set_value(gauge->arc, value);
    lv_label_set_text_fmt(gauge->value_label, "%u", (unsigned)value);
    lv_obj_set_style_arc_color(gauge->arc, lv_color_hex(rgb), LV_PART_INDICATOR);
    uint32_t scaled = (uint32_t)value * 22U;
    unsigned i = scaled / maximum, frac = scaled % maximum;
    if(i >= 22) { i=21; frac=maximum; }
    gauge->needle_pts[1].x = tips[i].x + ((int)tips[i+1].x - tips[i].x)*(int)frac/maximum;
    gauge->needle_pts[1].y = tips[i].y + ((int)tips[i+1].y - tips[i].y)*(int)frac/maximum;
    lv_line_set_points(gauge->needle, gauge->needle_pts, 2);
    lv_obj_set_style_line_color(gauge->needle, lv_color_hex(rgb), 0);
}

static void gauge_create(gauge_t *gauge, lv_display_t *display,
                         uint16_t maximum, const char *title_text,
                         const char *unit_text, const char *max_text,
                         const gauge_colors_t *colors)
{
    lv_obj_t *root=lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(root, lv_color_hex(colors->background), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    gauge->arc=lv_arc_create(root);
    lv_obj_set_size(gauge->arc, 218,218);
    lv_obj_center(gauge->arc);
    lv_arc_set_rotation(gauge->arc,135);
    lv_arc_set_bg_angles(gauge->arc,0,270);
    lv_arc_set_range(gauge->arc,0,maximum);
    lv_arc_set_value(gauge->arc,0);
    lv_obj_set_style_arc_width(gauge->arc,12,LV_PART_MAIN);
    lv_obj_set_style_arc_color(gauge->arc,lv_color_hex(colors->track),LV_PART_MAIN);
    lv_obj_set_style_arc_width(gauge->arc,12,LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(gauge->arc,lv_color_hex(colors->accent),LV_PART_INDICATOR);
    lv_obj_set_style_opa(gauge->arc,LV_OPA_TRANSP,LV_PART_KNOB);
    lv_obj_remove_flag(gauge->arc,LV_OBJ_FLAG_CLICKABLE);
    gauge->needle_pts[0].x=120;
    gauge->needle_pts[0].y=120;
    gauge->needle_pts[1]=tips[0];
    gauge->needle=lv_line_create(root);
    lv_obj_set_pos(gauge->needle,0,0);
    lv_obj_set_size(gauge->needle,240,240);
    lv_obj_set_style_line_width(gauge->needle,3,0);
    lv_obj_set_style_line_rounded(gauge->needle,true,0);
    lv_obj_set_style_line_color(gauge->needle,lv_color_hex(colors->accent),0);
    lv_line_set_points(gauge->needle,gauge->needle_pts,2);
    lv_obj_t *title=lv_label_create(root);
    put_text(title,title_text,0,-36,&lv_font_montserrat_14,colors->text);
    gauge->value_label=lv_label_create(root);
    put_text(gauge->value_label,"--",0,70,&lv_font_montserrat_28,colors->value);
    lv_obj_t *unit=lv_label_create(root);
    put_text(unit,unit_text,0,94,&lv_font_montserrat_14,colors->text);
    lv_obj_t *min=lv_label_create(root), *max=lv_label_create(root);
    put_text(min,"0",-75,78,&lv_font_montserrat_14,colors->text);
    put_text(max,max_text,75,78,&lv_font_montserrat_14,colors->text);
}

void dashboard_speedometer_create(lv_display_t *display)
{
    gauge_create(&speed_gauge, display, SPEED_MAX, "VELOCIDAD", "km/h", "220",
                 &speed_colors);
}

void dashboard_speedometer_set(uint16_t kmh, bool valid)
{
    uint32_t rgb = kmh < 70 ? 0x29B6F6 : kmh < 130 ? 0xFFC247 : 0xFF536B;
    gauge_set(&speed_gauge, kmh, SPEED_MAX, valid, rgb);
}

void dashboard_rpm_create(lv_display_t *display)
{
    gauge_create(&rpm_gauge, display, RPM_MAX, "REVOLUCIONES", "rpm", "6000",
                 &rpm_colors);
}

void dashboard_rpm_set(uint16_t rpm, bool valid)
{
    gauge_set(&rpm_gauge, rpm, RPM_MAX, valid, rpm_colors.accent);
}
