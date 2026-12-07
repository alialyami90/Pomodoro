/* LVGL smoke test for the generated assets: renders a Focus-like screen with real LVGL 9.2 on the PC
 * (plate mask + growing lv_line strokes, two-label timer, rotated live-text stamp, thumbnails, fonts)
 * into a PPM. Run ./run.sh; it writes docs/ui/reference/lvgl-smoke.png. */
#include "lvgl.h"
#include "herb_images.h"
#include "herb_fonts.h"
#include "herb_species.h"
#include <stdio.h>
#include <string.h>
static uint16_t fb[320*240];
static uint32_t tick;
static uint32_t tick_cb(void){ return tick; }
static void flush(lv_display_t *d, const lv_area_t *a, uint8_t *px){
  uint16_t *p=(uint16_t*)px; for(int y=a->y1;y<=a->y2;y++) for(int x=a->x1;x<=a->x2;x++) fb[y*320+x]=*p++;
  lv_display_flush_ready(d);
}
#define PAPER lv_color_hex(0xF6F1E6)
#define BLUE lv_color_hex(0x2F52A0)
#define ORANGE lv_color_hex(0xFF6A2B)
static lv_obj_t *mask(lv_obj_t *par, const herb_mask_t *m, int fx, int fy, lv_color_t c, lv_opa_t opa){
  lv_obj_t *i=lv_image_create(par); lv_image_set_src(i,m->img); lv_obj_set_pos(i,fx+m->x,fy+m->y);
  lv_obj_set_style_image_recolor(i,c,0); lv_obj_set_style_image_recolor_opa(i,LV_OPA_COVER,0); lv_obj_set_style_image_opa(i,opa,0); return i;
}
static lv_obj_t *label(lv_obj_t *par,const lv_font_t*f,const char*t,int x,int y,lv_color_t c){
  lv_obj_t*l=lv_label_create(par); lv_label_set_text(l,t); lv_obj_set_style_text_font(l,f,0); lv_obj_set_style_text_color(l,c,0); lv_obj_set_pos(l,x,y); return l;
}
static lv_point_precise_t pts[64][400];
int main(void){
  lv_init(); lv_tick_set_cb(tick_cb);
  lv_display_t *d=lv_display_create(320,240); static uint8_t buf[320*240*2];
  lv_display_set_buffers(d,buf,NULL,sizeof(buf),LV_DISPLAY_RENDER_MODE_FULL); lv_display_set_flush_cb(d,flush);
  lv_obj_t *s=lv_screen_active(); lv_obj_set_style_bg_color(s,PAPER,0); lv_obj_set_style_pad_all(s,0,0);
  /* Focus screen, fern 70% */
  label(s,&herb_font_mono_sb_10,"PLATE 04 \xc2\xb7 DRAWING",12,10,BLUE);
  label(s,&herb_font_mono_sb_10,"TUE 8 DEC",249,10,BLUE);
  lv_obj_t *rule=lv_obj_create(s); lv_obj_remove_style_all(rule); lv_obj_set_size(rule,296,1); lv_obj_set_pos(rule,12,27); lv_obj_set_style_bg_color(rule,BLUE,0); lv_obj_set_style_bg_opa(rule,LV_OPA_COVER,0);
  const herb_species_t *sp=&herb_species[HERB_FERN]; const herb_plate_images_t *im=&herb_plate_images[HERB_FERN];
  int fx=13, fy=43; mask(s,&im->l_todo,fx,fy,BLUE,140);
  int done = sp->n_strokes*7/10, li=0;
  for(int k=0;k<done;k++) for(int j=0;j<sp->strokes[k].n_sub;j++){ const herb_subpath_t*sb=&sp->strokes[k].sub[j];
    for(int q=0;q<sb->n;q++){ pts[li][q].x=fx+sb->pts[2*q]*124/1000; pts[li][q].y=fy+sb->pts[2*q+1]*161/1300; }
    lv_obj_t*ln=lv_line_create(s); lv_line_set_points(ln,pts[li],sb->n); lv_obj_set_style_line_width(ln,3,0); lv_obj_set_style_line_color(ln,BLUE,0); lv_obj_set_style_line_rounded(ln,true,0); li++; }
  label(s,&herb_font_fr_i_18,"Filix patientia",148,38,BLUE);
  label(s,&herb_font_mono_r_10,"PATIENCE FERN \xc2\xb7 NO. 4",148,60,BLUE);
  lv_obj_t*o=label(s,&herb_font_fr_sb_60,"07:18",151,82,ORANGE); lv_obj_set_style_text_letter_space(o,-2,0);
  o=label(s,&herb_font_fr_sb_60,"07:18",148,80,BLUE); lv_obj_set_style_text_letter_space(o,-2,0);
  /* stamp */
  lv_obj_t*st=lv_obj_create(s); lv_obj_remove_style_all(st); lv_obj_set_size(st,60,60); lv_obj_set_pos(st,250,170);
  lv_obj_set_style_radius(st,LV_RADIUS_CIRCLE,0); lv_obj_set_style_border_width(st,2,0); lv_obj_set_style_border_color(st,ORANGE,0);
  lv_obj_set_style_transform_rotation(st,-140,0); lv_obj_set_style_transform_pivot_x(st,30,0); lv_obj_set_style_transform_pivot_y(st,30,0);
  lv_obj_t*sl=lv_label_create(st); lv_label_set_text(sl,"NO. 4\n11:35\n8 DEC"); lv_obj_set_style_text_font(sl,&herb_font_mono_sb_10,0); lv_obj_set_style_text_color(sl,ORANGE,0); lv_obj_set_style_text_align(sl,LV_TEXT_ALIGN_CENTER,0); lv_obj_center(sl);
  /* folio thumb + day thumb */
  mask(s,&herb_plate_images[HERB_NEPETA].f_fill,180,165,ORANGE,255); mask(s,&herb_plate_images[HERB_NEPETA].f_line,180,165,BLUE,255);
  mask(s,&herb_plate_images[HERB_GINKGO].d_fill,140,180,ORANGE,255); mask(s,&herb_plate_images[HERB_GINKGO].d_line,140,180,BLUE,255);
  label(s,&herb_font_fr_r_22,"+\xe2\x88\x92",20,205,BLUE); label(s,&herb_font_mono_sb_12,"skip break \xe2\x86\x92",150,150,BLUE);
  lv_refr_now(d);
  FILE*f=fopen("out.ppm","wb"); fprintf(f,"P6 320 240 255\n");
  for(int i=0;i<320*240;i++){ uint16_t c=fb[i]; unsigned char rgb[3]={(c>>11)<<3,((c>>5)&63)<<2,(c&31)<<3}; fwrite(rgb,1,3,f);} fclose(f);
  return 0;
}
