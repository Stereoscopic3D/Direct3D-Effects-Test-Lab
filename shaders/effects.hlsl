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
#if LEGACY9
float4 PSMain(VSOut i):COLOR0{
#else
float4 PSMain(VSOut i):SV_TARGET{
#endif
float3 n=normalize(i.normal);float3 lightPos=float3(-2.4,4.2,-1.2);float3 l=normalize(lightPos-i.world);float3 v=normalize(float3(3.1,2.25,-5.1)-i.world);float ndl=saturate(dot(n,l));float3 base=i.normal.y>.8?float3(.42,.39,.32):float3(.18+.12*saturate(i.uv.x),.42,.76);float shadow=1;if(i.world.y<-.68){float angle=Params.x*.55;float c=cos(angle),sn=sin(angle);float3 origin=i.world-float3(0,0,1.6);float3 direction=lightPos-i.world;float3 ro=float3(origin.x*c-origin.z*sn,origin.y,origin.x*sn+origin.z*c);float3 rd=float3(direction.x*c-direction.z*sn,direction.y,direction.x*sn+direction.z*c);float3 inv=1.0/max(abs(rd),float3(.00001,.00001,.00001))*sign(rd);float3 t0=(-.7-ro)*inv;float3 t1=(.7-ro)*inv;float3 tmin=min(t0,t1);float3 tmax=max(t0,t1);float enter=max(max(tmin.x,tmin.y),tmin.z);float leave=min(min(tmax.x,tmax.y),tmax.z);if(leave>max(enter,0)&&enter<1)shadow=.22;}float ao=saturate(.88-.12*abs(n.y)-.04*length(i.world));float3 color=base;int mode=(int)Params.y;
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
return float4(saturate(color),1);
}
