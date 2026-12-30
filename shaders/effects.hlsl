#if LEGACY9
float4 Params : register(c0);
#else
cbuffer EffectParams : register(b0) { float4 Params; };
#endif
struct VSIn { float4 position : POSITION; float2 uv : TEXCOORD0; };
#if LEGACY9
struct VSOut { float4 position : POSITION; float2 uv : TEXCOORD0; };
#else
struct VSOut { float4 position : SV_POSITION; float2 uv : TEXCOORD0; };
#endif
VSOut VSMain(VSIn i) { VSOut o; o.position=i.position; o.uv=i.uv; return o; }
float3 Scene(float2 uv,out float3 normal,out float depth,out float3 world,out float3 albedo) {
float2 p=(uv-.5)*float2(1.65,1.0);float3 ro=float3(0,1.05,-3.4);float3 rd=normalize(float3(p.x,p.y,1.45));float3 sphere=float3(0,.62,1.35);float3 oc=ro-sphere;float b=dot(oc,rd);float h=b*b-dot(oc,oc)+.62*.62;float ts=1e4;if(h>0)ts=-b-sqrt(h);float tp=(0.0-ro.y)/rd.y;if(tp<0)tp=1e4;bool hitSphere=ts<tp;float t=min(ts,tp);world=ro+rd*t;depth=t;if(hitSphere){normal=normalize(world-sphere);albedo=float3(.18,.48,.82);}else{normal=float3(0,1,0);albedo=float3(.48,.43,.34);}return albedo;
}
#if LEGACY9
float4 PSMain(VSOut i) : COLOR0 {
#else
float4 PSMain(VSOut i) : SV_TARGET {
#endif
float3 n,w,a;float d;float3 base=Scene(i.uv,n,d,w,a);float3 lightPos=float3(-1.3,2.6,-.2);float3 l=normalize(lightPos-w);float3 v=normalize(float3(0,1.05,-3.4)-w);float ndl=saturate(dot(n,l));float shadow=1;if(w.y<.001&&w.z>-.2){float2 q=w.xz-lightPos.xz;shadow=length(q-float2(.2,.8))<.48?.28:1;}float ao=1-saturate((1-n.y)*.48+exp(-max(d,0)*.22)*.16);float3 color=base;int mode=(int)Params.y;
if(mode==0)color=base;
else if(mode==1)color=base*(.16+ndl)+.12;
else if(mode==2)color=base*(.12+ndl)+pow(saturate(dot(reflect(-l,n),v)),28);
else if(mode==3)color=base*(.16+ndl*shadow)+.12;
else if(mode==4)color=base*(.18+ndl)*ao;
else if(mode==5){float3 r=reflect(-v,n);float3 env=lerp(float3(.05,.08,.12),float3(.28,.55,.82),saturate(r.y*.5+.5));color=lerp(base,env,.72);}
else if(mode==6){float bands=ndl>.72?1:ndl>.35?.62:.25;color=base*(.12+bands);}
else if(mode==7){float fog=saturate((d-2)/5.5);color=lerp(base*(.18+ndl),float3(.48,.58,.68),fog);}
else if(mode==8){float3 lit=base*(.12+ndl);color=lit+max(lit-.45,0)*1.8;}
else if(mode==9){float3 ambient=base*ao*.28;float3 direct=base*ndl;color=ambient+direct;}
else if(mode==10)color=n*.5+.5;
else if(mode==11)color=base*(.18*ao+ndl);
else if(mode==12){float z=saturate(d/7);color=float3(z,z,z);}
else if(mode==13){float rim=pow(1-saturate(dot(n,v)),2.5);color=base*(.18+ndl)+float3(.25,.65,1)*rim;}
else if(mode==14){float bump=.5+.5*sin(w.x*18)*sin(w.z*18);color=base*(.2+ndl)*lerp(.65,1.3,bump);}
float vignette=saturate(1-dot((i.uv-.5)*1.35,(i.uv-.5)*1.35)*.45);return float4(saturate(color*vignette),1);
}
