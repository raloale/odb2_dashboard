#include "dashboard.h"
#include <stdint.h>

#define SPEED_MAX 220
static lv_obj_t *arc, *value_label, *status_label, *needle;
static lv_point_precise_t needle_pts[2] = {{120,120},{120,48}};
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
void dashboard_speedometer_set(uint16_t kmh, bool valid)
{
    if(!arc) return;
    if(!valid) {
        lv_label_set_text(value_label, "--");
        lv_label_set_text(status_label, "SIN CAN");
        lv_obj_set_style_text_color(status_label, lv_color_hex(0xFF6677), 0);
        return;
    }
    if(kmh > SPEED_MAX) kmh = SPEED_MAX;
    lv_arc_set_value(arc, kmh);
    lv_label_set_text_fmt(value_label, "%u", (unsigned)kmh);
    lv_label_set_text(status_label, "CAN1 / PID 0D");
    lv_obj_set_style_text_color(status_label, lv_color_hex(0x9CB3C9), 0);
    uint32_t rgb = kmh < 70 ? 0x29B6F6 : kmh < 130 ? 0xFFC247 : 0xFF536B;
    lv_obj_set_style_arc_color(arc, lv_color_hex(rgb), LV_PART_INDICATOR);
    unsigned i = kmh/10, frac = kmh%10;
    if(i >= 22) { i=21; frac=10; }
    needle_pts[1].x = tips[i].x + ((int)tips[i+1].x - tips[i].x)*(int)frac/10;
    needle_pts[1].y = tips[i].y + ((int)tips[i+1].y - tips[i].y)*(int)frac/10;
    lv_line_set_points(needle, needle_pts, 2);
    lv_obj_set_style_line_color(needle, lv_color_hex(rgb), 0);
}
void dashboard_speedometer_create(lv_display_t *display)
{
    lv_obj_t *root=lv_display_get_screen_active(display);
    lv_obj_set_style_bg_color(root, lv_color_hex(0x071522), 0);
    lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
    lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
    arc=lv_arc_create(root);
    lv_obj_set_size(arc, 218,218);
    lv_obj_center(arc);
    lv_arc_set_rotation(arc,135);
    lv_arc_set_bg_angles(arc,0,270);
    lv_arc_set_range(arc,0,SPEED_MAX);
    lv_arc_set_value(arc,0);
    lv_obj_set_style_arc_width(arc,12,LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc,lv_color_hex(0x294157),LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc,12,LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc,lv_color_hex(0x29B6F6),LV_PART_INDICATOR);
    lv_obj_set_style_opa(arc,LV_OPA_TRANSP,LV_PART_KNOB);
    lv_obj_remove_flag(arc,LV_OBJ_FLAG_CLICKABLE);
    needle=lv_line_create(root);
    lv_obj_set_pos(needle,0,0);
    lv_obj_set_size(needle,240,240);
    lv_obj_set_style_line_width(needle,3,0);
    lv_obj_set_style_line_rounded(needle,true,0);
    lv_line_set_points(needle,needle_pts,2);
    lv_obj_t *title=lv_label_create(root);
    put_text(title,"VELOCIDAD",0,-56,&lv_font_montserrat_14,0xA8BCD1);
    value_label=lv_label_create(root);
    put_text(value_label,"--",0,-10,&lv_font_montserrat_28,0xFFFFFF);
    lv_obj_t *unit=lv_label_create(root);
    put_text(unit,"km/h",0,24,&lv_font_montserrat_14,0xA8BCD1);
    status_label=lv_label_create(root);
    put_text(status_label,"SIN CAN",0,56,&lv_font_montserrat_14,0xFF6677);
    lv_obj_t *min=lv_label_create(root), *max=lv_label_create(root);
    put_text(min,"0",-75,78,&lv_font_montserrat_14,0xA8BCD1);
    put_text(max,"220",75,78,&lv_font_montserrat_14,0xA8BCD1);
    dashboard_speedometer_set(0,false);
}
