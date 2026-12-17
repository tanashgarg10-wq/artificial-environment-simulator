// Light timer B | case for the 99 x 97 mm, 5 V controller only.
// Units mm. Coordinates viewed from the top, LCD readable. PHYSICAL FIT NOT TESTED.
// Set part to "base", "lid" (exterior down for printing), or "assembled".
part = "base";
$fn=80;
W=120; D=116; wall=2.4; floor_t=2.8;
pcb_x=5; pcb_top_y=106.5; pcb_seat=9.2; pcb_t=1.6;
seam=39.2; lid_t=2.8; panel_top=seam+lid_t;
usb_y=pcb_top_y-71.12; usb_z=25.25; usb_w=18; usb_h=12;
gland_y=pcb_top_y-82.5; gland_z=22.5; gland_d=12.5;
wx=pcb_x+49.55; wy=pcb_top_y-23.3; // viewing-area centre, reference 1602.
pcb_holes=[[4,4],[95,4],[4,93],[95,93]];
lid_posts=[[12,5],[108,5],[12,111],[108,111]];
eps=.03;
module rr(x,y,w,d,r,z,h){translate([x,y,z]) linear_extrude(height=h) hull()
  for(a=[r,w-r],b=[r,d-r]) translate([a,b]) circle(r=r);}
module cyl(x,y,z,d,h){translate([x,y,z])cylinder(d=d,h=h);}
module side_gland(d){translate([W-wall-1,gland_y,gland_z])rotate([0,90,0])cylinder(d=d,h=wall+2);}
module tab(front=true){
  y=front?-4.5:D+4.5; join=front?3:D-3;
  hull(){cyl(60,y,0,12,3);cyl(60,join,0,13,3);}
}
module base(){difference(){
 union(){
  difference(){rr(0,0,W,D,5,0,seam);rr(wall,wall,W-2*wall,D-2*wall,5-wall,floor_t,seam-floor_t+eps);}
  for(h=pcb_holes)cyl(pcb_x+h[0],pcb_top_y-h[1],floor_t-.2,7.0,pcb_seat-floor_t+.2);
  for(p=lid_posts)cyl(p[0],p[1],floor_t-.2,8.0,seam-floor_t+.2);
  tab(true);tab(false);
  // Optional cable-tie eye for a slack USB cable loop; entirely outside the shell.
  hull(){cyl(-5,usb_y-11,0,10,3);cyl(3,usb_y-11,0,10,3);}
 }
 for(h=pcb_holes)cyl(pcb_x+h[0],pcb_top_y-h[1],pcb_seat-5.7,2.6,5.7+eps);
 for(p=lid_posts)cyl(p[0],p[1],seam-7.6,2.6,7.6+eps);
 for(y=[-4.5,D+4.5])cyl(60,y,-eps,4.3,3+2*eps);
 hull(){for(dy=[-1,1])cyl(-5,usb_y-11+dy,-eps,2.7,3+2*eps);}
 translate([-1,usb_y-usb_w/2,usb_z-usb_h/2])cube([wall+2,usb_w,usb_h]);side_gland(gland_d);
}}
module inner_rim(){
 difference(){
  rr(2.8,2.8,W-5.6,D-5.6,2.2,seam-1.8,1.85);
  rr(4,4,W-8,D-8,1.3,seam-1.85,2.0);
  for(p=lid_posts)cyl(p[0],p[1],seam-2,9.2,2.2);
 }}
module lid(){
 difference(){
  union(){rr(0,0,W,D,5,seam,lid_t); inner_rim();}
  for(p=lid_posts)cyl(p[0],p[1],seam-.1,3.4,lid_t+.2);
  rr(wx-69/2,wy-19.5/2,69,19.5,1.0,seam-.2,lid_t+.4);
  // Clear sheet: 77 x 27 x 1 mm, 1 mm corner radii or clipped corners.
  // Rebate is 77.8 x 27.8 x 1.20; tape/bond thinly on underside.
  rr(wx-77.8/2,wy-27.8/2,77.8,27.8,1.1,seam-.03,1.23);
 }}
if(part=="base")base();
else if(part=="lid")translate([0,D,panel_top])rotate([180,0,0])lid();
else if(part=="assembled"){color("#30393e")base();color("#c9d4d1")lid();}
