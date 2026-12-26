/* IMA ADPCM, low nibble first, no headers: s16le on stdin, nibbles on stdout.
   SoundSystemXbox::Voice::next() decodes it. */
#include <stdio.h>
static const int S[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
static const int A[8]={-1,-1,-1,-1,2,4,6,8};
int main(void){short s;int pred=0,idx=0,n=0,out=0;
 while(fread(&s,2,1,stdin)==1){int st=S[idx],d=s-pred,c=0,diff=st>>3;if(d<0){c=8;d=-d;}
  if(d>=st){c|=4;d-=st;diff+=st;} if(d>=st>>1){c|=2;d-=st>>1;diff+=st>>1;} if(d>=st>>2){c|=1;diff+=st>>2;}
  pred+=c&8?-diff:diff;if(pred>32767)pred=32767;if(pred<-32768)pred=-32768;idx+=A[c&7];if(idx<0)idx=0;if(idx>88)idx=88;
  out|=c<<((n&1)*4);if(n&1){putchar(out);out=0;}n++;} if(n&1)putchar(out);return 0;}
