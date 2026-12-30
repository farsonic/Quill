/* Makes the .docx that tests/mkdocshapes.py's .doc comes from (through LibreOffice: soffice --headless
   --convert-to doc:"MS Word 97" shapes.docx, then mkdocshapes.py shapes.doc doc-shapes.doc 1027=3 1029=4).
   Build: cc -std=c99 -Icore core/*.c tests/mkdocshapes.c -o mkdocshapes; ./mkdocshapes OUT.docx */
#include <stdio.h>
#include <string.h>
#include "doc.h"
#include "docx.h"
#include "objfx.h"
#include "ink.h"
#include <stdlib.h>
static void put(Doc *d, int k, Pos *at){char t[8];pic_utf8(t,k);doc_insert(d,at,t,4,NULL);}
int main(int argc, char **argv){Doc*d=doc_new();Pos at=doc_start(d);int k;
doc_insert(d,&at,"Shapes: ",8,NULL);
k=doc_add_shape(d,SH_RECT,2000,1000); d->images[k].hrel=POS_COLUMN; d->images[k].vrel=POS_PARA; d->images[k].x=0; d->images[k].y=400; d->images[k].fill=0xFF8000; d->images[k].lcolor=0x008000; d->images[k].lwidth=16; put(d,k,&at);
k=doc_add_shape(d,SH_ELLIPSE,1500,1500); d->images[k].hrel=POS_COLUMN; d->images[k].vrel=POS_PARA; d->images[k].x=3000; d->images[k].y=400; put(d,k,&at);
k=doc_add_shape(d,SH_LINE,2000,500); d->images[k].hrel=POS_COLUMN; d->images[k].vrel=POS_PARA; d->images[k].x=5000; d->images[k].y=400; put(d,k,&at);
k=doc_add_shape(d,SH_DIAMOND,1200,1200); d->images[k].hrel=POS_COLUMN; d->images[k].vrel=POS_PARA; d->images[k].x=7000; d->images[k].y=400; put(d,k,&at);
k=doc_add_shape(d,-1,3000,1200); d->images[k].hrel=POS_COLUMN; d->images[k].vrel=POS_PARA; d->images[k].x=0; d->images[k].y=2400;
{ Para *p = para_new(&d->styles[0].pf,&d->styles[0].cf); para_append(p,"Text in the box",15,&d->styles[0].cf); d->images[k].text->p=(Para**)malloc(sizeof(Para*)); d->images[k].text->p[0]=p; d->images[k].text->np=1; }
put(d,k,&at);
{ Image im; Freeform *f=ff_new(1000,1000); i32 xy[]={0,1000, 500,0, 1000,1000, 250,600}; ff_add_path(f,xy,4,1);
img_defaults(&im); im.kind=OBJ_SHAPE; im.shape=SH_FREEFORM; im.ff=f; im.cx=1500; im.cy=1500; im.fill=0x00C000; im.lstyle=PB_SINGLE; im.lwidth=6; im.lcolor=0;
im.hrel=POS_COLUMN; im.vrel=POS_PARA; im.x=5000; im.y=2400; im.wrap=WRAP_SQUARE; k=doc_take_object(d,&im); put(d,k,&at); }
doc_insert(d,&at," end.",5,NULL);
printf("%d\n",doc_save_file(d,argc > 1 ? argv[1] : "shapes.docx"));}
