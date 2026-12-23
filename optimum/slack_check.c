#include <stdint.h>
#include <assert.h>
#include <stdio.h>
typedef int64_t I;
static I sq(I x) {return x*x;}
static I norm(const I x[4]) {return sq(x[0])+sq(x[1])+sq(x[2])+sq(x[3]);}
static void mulconj(const I w[4],const I x[4],I out[4]){
  out[0]=w[0]*x[0]+w[1]*x[1]+w[2]*x[2]+w[3]*x[3];
  for(int i=1;i<4;i++){int j=i%3+1,k=j%3+1;out[i]=w[0]*x[i]-w[i]*x[0]-w[j]*x[k]+w[k]*x[j];}
}
static int sq4(I n,I *x,int t){
 if(t==0)return n==0;
 for(I a=0;a*a<=n;a++)if(sq4(n-a*a,x+1,t-1)){*x=a;return 1;}
 return 0;
}
static int half;
static int see(I m,const I x[4]){
 I d[4],y[4],z[4];
 for(I a=0;a*a<=4*m;a++)for(I b=-2*9;b<=18;b++)for(I c=-18;c<=18;c++){
    if((a-b)%2 ||(a-c)%2) continue;
    I e=4*m-a*a-b*b-c*c;
    if(e<0)continue;
    for(I f=-18;f<=18;f++)if(f*f==e && !((a-f)%2)){
      d[0]=a;d[1]=b;d[2]=c;d[3]=f;
      mulconj(d,x,y);
      int ok=1;
      for(int l=0;l<4;l++)if(y[l]%m||(y[l]-y[0])%(2*m))ok=0;
      if(!ok)continue;
      if(y[0]%(2*m)){
        half++;
        for(int l=0;l<4;l++)if((y[l]-m)%(4*m))y[l]=-y[l];
        for(int l=0;l<4;l++){
          z[l]=0;
          for(int i=0;i<4;i++)z[l]+=(l==0||i==0||i==l?1:-1)*y[i];
        }
      }else for(int l=0;l<4;l++)z[l]=2*y[l];
      for(int l=0;l<4;l++){assert(!(z[l]%(4*m)));z[l]/=4*m;}
      assert(norm(z)*m==norm(x));
      return 1;
    }
 }
 return 0;
}
int main(void){
 int count=0,small=0;
 for(I b=1;b<=36;b++) for(I z=1;z<=63;z++){
   I X=b*z,T=X*X-b,W=1,t=T;
   if(!T)continue;
   while(!(t%4)){W*=2;t/=4;}
   I x[4];
   if(X<6*W){small++;assert(sq4(t,x,4));}
   else{
       I q=X/W-1;
       while(t%8==7?!(q%2):q%4)q--;
       I c=X-q*W;
       assert(c>=W && c<5*W);
       x[0]=q;
       assert(sq4(t-q*q,x+1,3));
   }
   for(int i=0;i<4;i++)x[i]*=W;
   assert(norm(x)==T);
   assert(see(b,x));count++;
 }
 printf("%d verified, %d small, %d half\n",count,small,half);
}
