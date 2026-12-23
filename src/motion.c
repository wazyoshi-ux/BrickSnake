#include "motion.h"

static MotionPoint center(Point p, int cell, int left, int top) {
    return (MotionPoint){left+p.x*cell+cell/2, top+p.y*cell+cell/2};
}
static MotionPoint mix(MotionPoint a, MotionPoint b, float t) {
    return (MotionPoint){a.x+(int)((b.x-a.x)*t), a.y+(int)((b.y-a.y)*t)};
}
static void append(MotionPoint *p, int *n, MotionPoint q) {
    if(!*n || p[*n-1].x!=q.x || p[*n-1].y!=q.y) p[(*n)++]=q;
}
int motion_path(const Game *g, const Game *old, float phase,
                MotionPoint *p, int cell, int left, int top) {
    int n=0;
    if(!old || old->length<2 || g->length<old->length || g->length>old->length+1) {
        for(int i=0;i<g->length;i++) append(p,&n,center(g->body[i],cell,left,top));
        return n;
    }
    if(phase<0) phase=0;
    if(phase>1) phase=1;
    MotionPoint head=center(old->body[0],cell,left,top);
    append(p,&n,mix(head,center(g->body[0],cell,left,top),phase));
    /* Preserve each grid corner while the body travels around it. */
    int grew=g->length>old->length;
    for(int i=0;i<old->length-(grew?0:1);i++)
        append(p,&n,center(old->body[i],cell,left,top));
    MotionPoint tail=center(old->body[old->length-1],cell,left,top);
    if(!grew) tail=mix(tail,center(old->body[old->length-2],cell,left,top),phase);
    append(p,&n,tail);
    return n;
}
MotionPoint motion_sample(const MotionPoint *p, int n, int distance) {
    if(n<=0) return (MotionPoint){0,0};
    for(int i=1;i<n;i++) {
        int dx=p[i].x-p[i-1].x, dy=p[i].y-p[i-1].y;
        int len=(dx<0?-dx:dx)+(dy<0?-dy:dy);
        if(distance<=len && len) return (MotionPoint){p[i-1].x+dx*distance/len,
                                                     p[i-1].y+dy*distance/len};
        distance-=len;
    }
    return p[n-1];
}
