#if LEGACY9
row_major float4x4 World : register(c0);
row_major float4x4 WorldViewProjection : register(c4);
float4 Params : register(c0);
#else
cbuffer EffectParams : register(b0){row_major float4x4 World;row_major float4x4 WorldViewProjection;float4 Params;};
#endif
struct VSIn{float3 position:POSITION;float3 normal:NORMAL;float2 uv:TEXCOORD0;};
struct VSOut{
#if LEGACY9
float4 position:POSITION;
#else
float4 position:SV_POSITION;
#endif
float3 world:TEXCOORD0;float3 normal:TEXCOORD1;float2 uv:TEXCOORD2;float depth:TEXCOORD3;};
VSOut VSMain(VSIn i){VSOut o;float4 p=float4(i.position,1);o.position=mul(p,WorldViewProjection);o.world=mul(p,World).xyz;o.normal=normalize(mul(float4(i.normal,0),World).xyz);o.uv=i.uv;o.depth=o.position.z/o.position.w;return o;}
float CubeOcclusion(float3 p,float3 lightPos){
if(p.y>-.68)return 0;
float angle=Params.x*.55;float c=cos(angle),s=sin(angle);
float3 origin=p-float3(0,0,1.6);float3 direction=lightPos-p;
float3 ro=float3(origin.x*c-origin.z*s,origin.y,origin.x*s+origin.z*c);
float3 rd=float3(direction.x*c-direction.z*s,direction.y,direction.x*s+direction.z*c);
float3 safeRd=float3(abs(rd.x)<.00001?(rd.x<0?-.00001:.00001):rd.x,abs(rd.y)<.00001?(rd.y<0?-.00001:.00001):rd.y,abs(rd.z)<.00001?(rd.z<0?-.00001:.00001):rd.z);
float3 inv=1.0/safeRd;float3 t0=(-.7-ro)*inv;float3 t1=(.7-ro)*inv;
float3 tmin=min(t0,t1);float3 tmax=max(t0,t1);
float enter=max(max(tmin.x,tmin.y),tmin.z);float leave=min(min(tmax.x,tmax.y),tmax.z);
return leave>max(enter,0)&&enter<1?1:0;
}
float SoftCubeShadow(float3 p,float radius,int grid){
float occlusion=0;int samples=0;int halfGrid=(grid-1)/2;
for(int y=-halfGrid;y<=halfGrid;y++)for(int x=-halfGrid;x<=halfGrid;x++){
float2 offset=float2(x,y)*(radius/max(1,halfGrid));
occlusion+=CubeOcclusion(p,float3(-2.4+offset.x,4.2,-1.2+offset.y));samples++;
}
return 1-occlusion/max(1,samples);
}
float DistributionGGX(float ndh,float roughness){
float a=roughness*roughness;float a2=a*a;float d=ndh*ndh*(a2-1)+1;
return a2/max(3.14159265*d*d,.00001);
}
float GeometrySchlick(float ndv,float roughness){
float k=(roughness+1)*(roughness+1)/8;
return ndv/max(ndv*(1-k)+k,.00001);
}
float3 FresnelSchlick(float cosTheta,float3 f0){
return f0+(1-f0)*pow(1-saturate(cosTheta),5);
}
#if LEGACY9
float4 PSMain(VSOut i):COLOR0{
#else
float4 PSMain(VSOut i):SV_TARGET{
#endif
float3 n=normalize(i.normal);float3 lightPos=float3(-2.4,4.2,-1.2);float3 toLight=lightPos-i.world;float distanceToLight=length(toLight);float3 l=normalize(toLight);float3 v=normalize(float3(3.1,2.25,-5.1)-i.world);float ndl=saturate(dot(n,l));float ndv=max(saturate(dot(n,v)),.001);
float3 base=i.normal.y>.8?float3(.42,.39,.32):float3(.18+.12*saturate(i.uv.x),.42,.76);
float shadow=1-CubeOcclusion(i.world,lightPos);float ao=saturate(.88-.12*abs(n.y)-.04*length(i.world));float3 color=base;int mode=(int)Params.y;
if(mode==0)color=base*(.2+ndl)+.08;
else if(mode==1)color=base*(.12+ndl);
else if(mode==2)color=base*(.12+ndl)+pow(saturate(dot(reflect(-l,n),v)),32);
else if(mode==3)color=base*(.15+ndl*shadow);
else if(mode==4)color=base*(.18+ndl)*ao;
else if(mode==5){float3 r=reflect(-v,n);float3 env=lerp(float3(.04,.07,.12),float3(.22,.52,.86),saturate(r.y*.5+.5));color=lerp(base,env,.68);}
else if(mode==6){float bands=ndl>.72?1:ndl>.35?.62:.25;color=base*(.12+bands);}
else if(mode==7){float fog=saturate((length(i.world)-2.0)/8.0);color=lerp(base*(.15+ndl),float3(.48,.58,.68),fog);}
else if(mode==8){float3 lit=base*(.12+ndl);color=lit+max(lit-.45,0)*1.8;}
else if(mode==9){float3 ambient=base*ao*.28;float3 direct=base*ndl;color=ambient+direct;}
else if(mode==10)color=n*.5+.5;
else if(mode==11)color=base*(.18*ao+ndl);
else if(mode==12){float z=saturate(i.depth);color=float3(z,z,z);}
else if(mode==13){float rim=pow(1-saturate(dot(n,v)),2.5);color=base*(.18+ndl)+float3(.25,.65,1)*rim;}
else if(mode==14){float bump=.5+.5*sin(i.world.x*18+Params.x)*sin(i.world.z*18);color=base*(.2+ndl)*lerp(.65,1.3,bump);}
else if(mode==15){float3 h=normalize(l+v);float spec=pow(saturate(dot(n,h)),48);color=base*(.12+ndl)+spec*.55;}
else if(mode==16){
float3 h=normalize(l+v);float roughness=.28;float ndh=saturate(dot(n,h));float vdh=saturate(dot(v,h));
float3 f0=float3(.04,.04,.04);float3 f=FresnelSchlick(vdh,f0);
float d=DistributionGGX(ndh,roughness);float g=GeometrySchlick(ndv,roughness)*GeometrySchlick(max(ndl,.001),roughness);
float3 spec=(d*g*f)/max(4*ndv*max(ndl,.001),.001);float3 diffuse=(1-f)*base/3.14159265;
color=(diffuse+spec)*ndl+base*.08;
}
else if(mode==17){
float sigma2=.55*.55;float A=1-(.5*sigma2)/(sigma2+.33);float B=(.45*sigma2)/(sigma2+.09);
float thetaI=acos(max(ndl,.001));float thetaR=acos(ndv);float alpha=max(thetaI,thetaR);float beta=min(thetaI,thetaR);
float3 projectedL=normalize(l-n*dot(l,n));float3 projectedV=normalize(v-n*dot(v,n));
float gamma=max(dot(projectedL,projectedV),0);
float diffuse=ndl*(A+B*gamma*sin(alpha)*tan(beta));
color=base*(.12+diffuse);
}
else if(mode==18){
float3 p0=float3(-2.4,4.2,-1.2);float3 p1=float3(2.8,3.1,1.5);float3 p2=float3(0,2.5,5);
float3 d0=p0-i.world;float3 d1=p1-i.world;float3 d2=p2-i.world;
float a0=saturate(dot(n,normalize(d0)))/(1+dot(d0,d0)*.12);
float a1=saturate(dot(n,normalize(d1)))/(1+dot(d1,d1)*.12);
float a2=saturate(dot(n,normalize(d2)))/(1+dot(d2,d2)*.12);
color=base*(.08+(a0+a1+a2)*1.7);
}
else if(mode==19){
float cone=smoothstep(.72,.88,dot(-l,float3(0,-1,0)));
float attenuation=1/(1+distanceToLight*.12+distanceToLight*distanceToLight*.035);
color=base*(.08+ndl*cone*attenuation*3);
}
else if(mode==20){
float attenuation=1/max(distanceToLight*distanceToLight,.15);
color=base*(.06+ndl*attenuation*5);
}
else if(mode==21){float s=SoftCubeShadow(i.world,.12,3);color=base*(.15+ndl*s);}
else if(mode==22){float s=SoftCubeShadow(i.world,.35,3);color=base*(.15+ndl*s);}
else if(mode==23){float s=SoftCubeShadow(i.world,.35,5);color=base*(.15+ndl*s);}
else if(mode==24){float radius=lerp(.06,.42,saturate(length(i.world-float3(0,0,1.6))*.25));float s=SoftCubeShadow(i.world,radius,5);color=base*(.15+ndl*s);}
return float4(saturate(color),1);
}