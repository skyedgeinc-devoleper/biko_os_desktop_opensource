#ifndef ASSETS_H
#define ASSETS_H
struct bootanim_info { int w,h,fps,n0,n1; };
extern const struct bootanim_info bootanim;
extern const unsigned char anim0_z[],anim1_ref_z[],anim1_scale[],wall_z[];
extern const unsigned anim0_z_len,anim1_ref_z_len,anim1_scale_len,wall_z_len;
extern const int wall_w,wall_h;
#endif
