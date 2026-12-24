// web_graficas.h — 2.0.5: GENERADO a partir de web_src/graficas.js (no se edita a mano).
// Las gráficas de la página web del tablero: el navegador las dibuja con los datos de /datos.json.
#pragma once
static const char GRAFICAS_JS[] PROGMEM = R"JS(// Tablero ESP32-C3 2.0.5: gráficas de la página web (curvas suaves, colores vivos, esquinas redondas)
const PAL={coral:'#FF6B6B',ambar:'#FFB347',sol:'#FFD93D',menta:'#06D6A0',cielo:'#4CC9F0',azul:'#4361EE',violeta:'#9B5DE5',rosa:'#F15BB5',texto:'#F7F9FF',suave:'#B9C4E0'};
let N=0;
const f1=(v,d=0)=>v==null||isNaN(v)?'--':Number(v).toLocaleString('es-CO',{minimumFractionDigits:d,maximumFractionDigits:d});
function suave(p){if(p.length<2)return'';let d=`M${p[0][0].toFixed(1)},${p[0][1].toFixed(1)}`;
 for(let i=0;i<p.length-1;i++){const a=p[i-1]||p[i],b=p[i],c=p[i+1],e=p[i+2]||c;
  d+=` C${(b[0]+(c[0]-a[0])/6).toFixed(1)},${(b[1]+(c[1]-a[1])/6).toFixed(1)} ${(c[0]-(e[0]-b[0])/6).toFixed(1)},${(c[1]-(e[1]-b[1])/6).toFixed(1)} ${c[0].toFixed(1)},${c[1].toFixed(1)}`;}return d;}
function grad(id,c1,c2,v=1,o1=1,o2=1){return `<linearGradient id="${id}" x1="0" y1="0" x2="${v?0:1}" y2="${v?1:0}"><stop offset="0" stop-color="${c1}" stop-opacity="${o1}"/><stop offset="1" stop-color="${c2}" stop-opacity="${o2}"/></linearGradient>`;}
function tarjeta(t,sub,cuerpo,c1,c2,defs=''){const k='t'+(N++);
 return `<svg class="tj" viewBox="0 0 360 230" xmlns="http://www.w3.org/2000/svg" font-family="Segoe UI,Roboto,Helvetica,Arial,sans-serif"><defs>${grad(k+'f','#1E2B52','#141C38')}${grad(k+'b',c1,c2,0)}${defs}</defs>`+
 `<rect width="360" height="230" rx="24" fill="url(#${k}f)"/><rect x="0" y="0" width="360" height="6" rx="3" fill="url(#${k}b)"/>`+
 `<circle cx="330" cy="30" r="46" fill="${c1}" opacity=".10"/><text x="22" y="38" font-size="18" font-weight="700" fill="${PAL.texto}">${t}</text>`+
 `<text x="22" y="58" font-size="12.5" fill="${PAL.suave}">${sub}</text>${cuerpo}</svg>`;}
function pildora(x,y,txt,col){const w=txt.length*7.2+18;return `<rect x="${x-w}" y="${y-16}" width="${w}" height="24" rx="12" fill="${col}" opacity=".22"/><text x="${x-w/2}" y="${y}" text-anchor="middle" font-size="13" font-weight="700" fill="${col}">${txt}</text>`;}
// 1. Ahora en la ciudad
function cAhora(d){if(d.temp==null)return'';const k='a'+N,hum=d.hum||0,r=34,cir=2*Math.PI*r,arc=cir*hum/100;
 const c=`<text x="22" y="140" font-size="64" font-weight="800" fill="url(#${k}t)">${f1(d.temp,0)}°</text>`+
 `<text x="24" y="172" font-size="14" fill="${PAL.suave}">se siente como ${f1(d.sens,0)}°</text><text x="24" y="196" font-size="14" fill="${PAL.suave}">${d.cielo||''}</text>`+
 `<circle cx="285" cy="135" r="${r}" fill="none" stroke="#2A3A66" stroke-width="12"/><circle cx="285" cy="135" r="${r}" fill="none" stroke="url(#${k}h)" stroke-width="12" stroke-linecap="round" stroke-dasharray="${arc.toFixed(1)} ${cir.toFixed(1)}" transform="rotate(-90 285 135)"/>`+
 `<text x="285" y="141" text-anchor="middle" font-size="19" font-weight="700" fill="${PAL.texto}">${f1(hum,0)}%</text><text x="285" y="190" text-anchor="middle" font-size="12" fill="${PAL.suave}">humedad</text>`;
 return tarjeta(d.ciudad||'Ahora','Temperatura y humedad ahora',c,PAL.ambar,PAL.coral,grad(k+'t',PAL.sol,PAL.coral)+grad(k+'h',PAL.cielo,PAL.azul,0));}
// 2. Próximas 12 horas: temperatura (curva) y lluvia (barras redondeadas)
function cHoras(d){const H=d.horas||[];if(H.length<3)return'';const k='h'+N,x0=30,x1=338,yT=78,yB=150,yL=200;
 const ts=H.map(h=>h[1]),lo=Math.floor(Math.min(...ts))-1,hi=Math.ceil(Math.max(...ts))+1,X=i=>x0+(x1-x0)*i/(H.length-1),Y=t=>yB-(t-lo)/(hi-lo)*(yB-yT);
 const pts=H.map((h,i)=>[X(i),Y(h[1])]),lin=suave(pts),iM=ts.indexOf(Math.max(...ts));let b='';const w=(x1-x0)/H.length*0.62;
 H.forEach((h,i)=>{const p=Math.max(0,h[2]||0);if(p>0){const hh=p/100*36;b+=`<rect x="${(X(i)-w/2).toFixed(1)}" y="${(yL-hh).toFixed(1)}" width="${w.toFixed(1)}" height="${hh.toFixed(1)}" rx="${Math.min(5,w/2).toFixed(1)}" fill="url(#${k}l)" opacity="${(0.45+p/180).toFixed(2)}"/>`;}
  if(i%3==0)b+=`<text x="${X(i).toFixed(1)}" y="222" text-anchor="middle" font-size="11.5" fill="${PAL.suave}">${h[0]} h</text>`;});
 const c=`<path d="${lin} L${x1},${yB+6} L${x0},${yB+6} Z" fill="url(#${k}a)"/><path d="${lin}" fill="none" stroke="url(#${k}c)" stroke-width="4" stroke-linecap="round"/>`+
 `<circle cx="${X(iM).toFixed(1)}" cy="${Y(ts[iM]).toFixed(1)}" r="6" fill="${PAL.sol}" stroke="#141C38" stroke-width="2"/><text x="${X(iM).toFixed(1)}" y="${(Y(ts[iM])-11).toFixed(1)}" text-anchor="middle" font-size="13" font-weight="700" fill="${PAL.sol}">${f1(ts[iM],0)}°</text>`+b;
 return tarjeta('Próximas 12 horas','Temperatura y probabilidad de lluvia',c,PAL.sol,PAL.cielo,grad(k+'a',PAL.ambar,PAL.ambar,1,.45,0)+grad(k+'c',PAL.sol,PAL.coral,0)+grad(k+'l',PAL.cielo,PAL.azul));}
// 3. Dólar hoy
function cDolar(d){const s=(d.dolar&&d.dolar.serie)||[];if(s.length<3&&d.trm==null)return'';const k='d'+N,x0=22,x1=338,yT=96,yB=196;let c='';
 if(s.length>=3){const lo=Math.min(...s),hi=Math.max(...s),r=(hi-lo)||1,pts=s.map((v,i)=>[x0+(x1-x0)*i/(s.length-1),yB-(v-lo)/r*(yB-yT)]),l=suave(pts),u=pts[pts.length-1];
  c+=`<path d="${l} L${x1},${yB+12} L${x0},${yB+12} Z" fill="url(#${k}a)"/><path d="${l}" fill="none" stroke="url(#${k}c)" stroke-width="3.5" stroke-linecap="round"/><circle cx="${u[0]}" cy="${u[1].toFixed(1)}" r="6" fill="${PAL.menta}"><animate attributeName="r" values="5;8;5" dur="1.6s" repeatCount="indefinite"/></circle>`;}
 const v=d.dolar&&d.dolar.var,col=v>0?PAL.coral:PAL.menta;
 c+=`<text x="22" y="92" font-size="30" font-weight="800" fill="${PAL.texto}">${f1(d.dolar&&d.dolar.p!=null?d.dolar.p:d.trm,2)}</text>`+(v!=null&&!isNaN(v)?pildora(338,86,(v>0?'+':'')+f1(v,2)+' %',col):'')+
 `<text x="22" y="222" font-size="12" fill="${PAL.suave}">TRM oficial: ${f1(d.trm,2)} COP</text>`;
 return tarjeta('Dólar hoy','Pesos colombianos por dólar',c,PAL.menta,PAL.cielo,grad(k+'a',PAL.menta,PAL.menta,1,.40,0)+grad(k+'c',PAL.cielo,PAL.menta,0));}
// 4. Cacao por semana
function cCacao(d){const C=d.cacao||{},S=C.sem||[];if(!S.length&&!C.kg)return'';const k='c'+N;let c=`<text x="22" y="96" font-size="30" font-weight="800" fill="url(#${k}t)">${f1(C.kg,0)} COP</text><text x="24" y="116" font-size="12.5" fill="${PAL.suave}">kilo en Tumaco · Agronet ${f1(C.ref,0)}</text>`;
 if(S.length>=2){const vs=S.map(s=>s[1]),lo=Math.min(...vs)*0.95,hi=Math.max(...vs),x0=22,x1=338,yB=204,hM=76,n=Math.max(S.length,6),p=(x1-x0)/n,w=p*0.62;
  S.forEach((s,i)=>{const h=8+(s[1]-lo)/((hi-lo)||1)*(hM-8),x=x0+i*p+(p-w)/2,ult=i==S.length-1;c+=`<rect x="${x.toFixed(1)}" y="${(yB-h).toFixed(1)}" width="${w.toFixed(1)}" height="${h.toFixed(1)}" rx="7" fill="url(#${k}${ult?'u':'b'})"/><text x="${(x+w/2).toFixed(1)}" y="222" text-anchor="middle" font-size="10.5" fill="${PAL.suave}">${s[0]}</text>`;});
  const pc=(vs[vs.length-1]/vs[0]-1)*100;c+=pildora(338,96,(pc>=0?'+':'')+f1(pc,1)+' %',pc>=0?PAL.menta:PAL.coral);}
 else c+=`<text x="22" y="170" font-size="13" fill="${PAL.suave}">La gráfica por semana aparece cuando la placa</text><text x="22" y="188" font-size="13" fill="${PAL.suave}">haya leído dos semanas de Agronet.</text>`;
 return tarjeta('Cacao en Colombia','Precio semanal (Agronet) y kilo en Tumaco',c,PAL.ambar,'#A0522D',grad(k+'t',PAL.sol,PAL.ambar,0)+grad(k+'b','#C98A4B','#7A4A22')+grad(k+'u',PAL.sol,PAL.ambar));}
// 5. Viento
function cViento(d){if(d.viento==null)return'';const k='v'+N,cx=96,cy=140,r=62;let m='';
 for(let a=0;a<360;a+=30){const t=a*Math.PI/180,l=a%90?6:11;m+=`<line x1="${(cx+Math.sin(t)*(r-l)).toFixed(1)}" y1="${(cy-Math.cos(t)*(r-l)).toFixed(1)}" x2="${(cx+Math.sin(t)*r).toFixed(1)}" y2="${(cy-Math.cos(t)*r).toFixed(1)}" stroke="${PAL.suave}" stroke-width="2" stroke-linecap="round" opacity=".7"/>`;}
 ['N','E','S','O'].forEach((n,i)=>{const t=i*Math.PI/2;m+=`<text x="${(cx+Math.sin(t)*(r-24)).toFixed(1)}" y="${(cy-Math.cos(t)*(r-24)+5).toFixed(1)}" text-anchor="middle" font-size="13" font-weight="700" fill="${n=='N'?PAL.coral:PAL.suave}">${n}</text>`;});
 const dir=d.vdir==null?0:d.vdir+180,cal=d.viento<2;
 const fle=cal?`<circle cx="${cx}" cy="${cy}" r="7" fill="${PAL.cielo}"/>`:`<g transform="rotate(${dir} ${cx} ${cy})"><path d="M${cx},${cy+42} L${cx},${cy-30}" stroke="${PAL.cielo}" stroke-opacity=".85" stroke-width="7" stroke-linecap="round"/><path d="M${cx-14},${cy-24} L${cx},${cy-50} L${cx+14},${cy-24} Z" fill="${PAL.cielo}" stroke="${PAL.cielo}" stroke-width="4" stroke-linejoin="round"/></g>`;
 const c=`<circle cx="${cx}" cy="${cy}" r="${r}" fill="#24345E" stroke="url(#${k}a)" stroke-width="4"/>${m}${fle}`+
 `<text x="196" y="128" font-size="44" font-weight="800" fill="${PAL.texto}">${f1(d.viento,0)}</text><text x="${200+String(f1(d.viento,0)).length*26}" y="128" font-size="15" fill="${PAL.suave}">km/h</text>`+
 `<text x="198" y="156" font-size="15" fill="${PAL.texto}">${cal?'':'del '+(d.vnom||'')}</text><text x="198" y="180" font-size="15" font-weight="700" fill="${PAL.menta}">${d.vfuerza||''}</text>`+
 (d.presion!=null?`<text x="198" y="206" font-size="12.5" fill="${PAL.suave}">presión ${f1(d.presion,0)} hPa</text>`:'');
 return tarjeta('Viento','Hacia dónde sopla y con qué fuerza',c,PAL.cielo,PAL.violeta,grad(k+'a',PAL.cielo,PAL.violeta,0)+grad(k+'f',PAL.violeta,PAL.cielo));}
// 6. Índice UV: medidor semicircular
function cUV(d){if(d.uv==null&&d.uvmax==null)return'';const k='u'+N,cx=180,cy=190,r=92,uv=d.uv||0,cols=[PAL.menta,PAL.sol,PAL.ambar,PAL.coral,PAL.violeta],lim=[0,3,6,8,11,13];let a='';
 const P=v=>{const t=Math.PI*(1-Math.min(v,13)/13);return[cx+Math.cos(t)*r,cy-Math.sin(t)*r];};
 for(let i=0;i<5;i++){const p=P(lim[i]+0.25),q=P(lim[i+1]-0.25);a+=`<path d="M${p[0].toFixed(1)},${p[1].toFixed(1)} A${r},${r} 0 0 1 ${q[0].toFixed(1)},${q[1].toFixed(1)}" fill="none" stroke="${cols[i]}" stroke-width="18" stroke-linecap="round"/>`;}
 const n=P(uv),nv=uv>=11?4:uv>=8?3:uv>=6?2:uv>=3?1:0,nom=['bajo','moderado','alto','muy alto','extremo'][nv];
 const c=a+`<circle cx="${n[0].toFixed(1)}" cy="${n[1].toFixed(1)}" r="14" fill="#141C38" stroke="${PAL.texto}" stroke-width="4"/><circle cx="${n[0].toFixed(1)}" cy="${n[1].toFixed(1)}" r="6" fill="${cols[nv]}"/>`+
 `<text x="${cx}" y="${cy-22}" text-anchor="middle" font-size="46" font-weight="800" fill="${cols[nv]}">${f1(uv,0)}</text><text x="${cx}" y="${cy}" text-anchor="middle" font-size="14" font-weight="700" fill="${PAL.suave}">${nom}</text>`+
 (d.uvmax!=null?pildora(338,58,'máx hoy '+f1(d.uvmax,0),cols[d.uvmax>=11?4:d.uvmax>=8?3:d.uvmax>=6?2:d.uvmax>=3?1:0]):'')+`<text x="${cx}" y="222" text-anchor="middle" font-size="12.5" fill="${PAL.texto}">${d.uvconsejo||''}</text>`;
 return tarjeta('Índice UV','Radiación del sol ahora',c,PAL.sol,PAL.violeta);}
// 7. El sol hoy: arco con el sol en su hora
function cSol(d){const hm=s=>{const m=/(\d+):(\d+)/.exec(s||'');return m?+m[1]*60+ +m[2]:null;},sr=hm(d.salida),ss=hm(d.puesta);if(sr==null||ss==null||ss<=sr)return'';
 const k='s'+N,x0=40,x1=320,by=190,ry=100,cx=(x0+x1)/2,rx=(x1-x0)/2,now=d.ahoraMin,dia=now!=null&&now>=sr&&now<=ss;
 const arco=`<path d="M${x0},${by} A${rx},${ry} 0 0 1 ${x1},${by}" fill="none" stroke="${PAL.suave}" stroke-width="2.5" stroke-dasharray="2 7" stroke-linecap="round"/>`;
 let c=`<rect x="22" y="${by}" width="316" height="2.5" rx="1.2" fill="${PAL.suave}" opacity=".6"/>`+arco,txt='';
 if(dia){const f=(now-sr)/(ss-sr),t=Math.PI*(1-f),sx=cx+Math.cos(t)*rx,sy=by-Math.sin(t)*ry;
  c=`<path d="M${x0},${by} A${rx},${ry} 0 0 1 ${sx.toFixed(1)},${sy.toFixed(1)} L${sx.toFixed(1)},${by} Z" fill="url(#${k}a)"/>`+c+`<circle cx="${sx.toFixed(1)}" cy="${sy.toFixed(1)}" r="30" fill="url(#${k}g)"/><circle cx="${sx.toFixed(1)}" cy="${sy.toFixed(1)}" r="13" fill="${PAL.sol}"/>`;
  const q=ss-now;txt=`quedan ${Math.floor(q/60)} h ${q%60} min`;}
 else{const q=now!=null&&now<sr?sr-now:null;txt=q!=null?`sale en ${Math.floor(q/60)} h ${q%60} min`:'de noche';c+=`<circle cx="${now!=null&&now<sr?x0:x1}" cy="${by}" r="11" fill="none" stroke="${PAL.sol}" stroke-width="3"/>`;}
 const luz=ss-sr;c+=`<text x="22" y="216" font-size="13" font-weight="700" fill="${PAL.texto}">sale ${d.salida}</text><text x="338" y="216" text-anchor="end" font-size="13" font-weight="700" fill="${PAL.texto}">se pone ${d.puesta}</text>`+
 `<text x="180" y="216" text-anchor="middle" font-size="12.5" font-weight="700" fill="${PAL.sol}">${txt}</text>`;
 return tarjeta('El sol hoy',`${Math.floor(luz/60)} h ${luz%60} min de luz del día`,c,PAL.sol,PAL.ambar,`<radialGradient id="${k}g"><stop offset="0" stop-color="${PAL.sol}" stop-opacity=".9"/><stop offset="1" stop-color="${PAL.sol}" stop-opacity="0"/></radialGradient>`+grad(k+'a',PAL.sol,PAL.sol,1,.30,.02));}
// 8. Inflación, meta y tasa del BanRep
function cEcon(d){const e=d.econ;if(!e||e.inf==null)return'';const k='e'+N,x0=22,x1=330,mx=Math.max(8,Math.ceil(Math.max(e.inf,e.tasa||0)*1.15/2)*2),X=v=>x0+(x1-x0)*Math.max(0,v)/mx;
 const bar=(y,v,id,et)=>`<text x="${x0}" y="${y-8}" font-size="13.5" fill="${PAL.texto}">${et}: <tspan font-weight="800">${f1(v,2)} %</tspan></text><rect x="${x0}" y="${y}" width="${x1-x0}" height="20" rx="10" fill="#2A3A66"/><rect x="${x0}" y="${y}" width="${Math.max(20,X(v)-x0).toFixed(1)}" height="20" rx="10" fill="url(#${k}${id})"/>`;
 const xm=X(e.meta||3);let c=bar(96,e.inf,'i','Inflación '+(e.mes||''))+bar(152,e.tasa,'t','Tasa BanRep')+
 [[92,120],[148,176]].map(r=>`<line x1="${xm.toFixed(1)}" y1="${r[0]}" x2="${xm.toFixed(1)}" y2="${r[1]}" stroke="${PAL.menta}" stroke-width="3" stroke-dasharray="4 4" stroke-linecap="round"/>`).join('')+`<text x="${(xm+6).toFixed(1)}" y="200" font-size="12.5" font-weight="700" fill="${PAL.menta}">meta ${f1(e.meta||3,0)} %</text>`+
 (e.real!=null?pildora(338,214,'tasa real '+f1(e.real,1)+' %',e.real>=0?PAL.menta:PAL.coral):'');
 return tarjeta('Inflación y tasa','Frente a la meta del Banco de la República',c,PAL.violeta,PAL.rosa,grad(k+'i',PAL.coral,PAL.rosa,0)+grad(k+'t',PAL.cielo,PAL.azul,0));}
// 9. Sismo cerca de la costa: mapa con ondas
const COSTA=[[7.6,-77.9],[7.1,-77.8],[6.6,-77.45],[6.2,-77.4],[5.7,-77.3],[5.5,-77.55],[4.95,-77.37],[4.3,-77.4],[3.9,-77.1],[3.3,-77.35],[2.9,-77.6],[2.6,-77.9],[2.3,-78.3],[1.9,-78.7],[1.6,-79.0],[1.25,-79.2],[0.97,-79.65],[0.6,-80.03],[0.1,-80.05],[-0.6,-80.5]];
function cSismo(d){const s=d.sismo;if(!s)return'';const k='z'+N,mx0=14,mx1=196,my0=70,my1=218,la0=-0.6,la1=7.6,lo0=-81.6,lo1=-75.8,X=lo=>mx0+(lo-lo0)/(lo1-lo0)*(mx1-mx0),Y=la=>my1-(la-la0)/(la1-la0)*(my1-my0);
 const p=COSTA.map(q=>[X(q[1]),Y(q[0])]),cos=suave(p),sx=X(s.lon),sy=Y(s.lat),tx=X(d.lon),ty=Y(d.lat);
 const ondas=[0,0.8].map(b=>`<circle cx="${sx.toFixed(1)}" cy="${sy.toFixed(1)}" r="6" fill="none" stroke="${PAL.coral}" stroke-width="2.5"><animate attributeName="r" values="6;30" dur="1.6s" begin="${b}s" repeatCount="indefinite"/><animate attributeName="opacity" values="1;0" dur="1.6s" begin="${b}s" repeatCount="indefinite"/></circle>`).join('');
 const c=`<clipPath id="${k}m"><rect x="${mx0}" y="${my0}" width="${mx1-mx0}" height="${my1-my0}" rx="16"/></clipPath><g clip-path="url(#${k}m)"><rect x="${mx0}" y="${my0}" width="${mx1-mx0}" height="${my1-my0}" fill="url(#${k}o)"/>`+
 `<path d="${cos} L${mx1+5},${Y(-0.6)} L${mx1+5},${Y(7.6)} Z" fill="url(#${k}t)"/><path d="${cos}" fill="none" stroke="#C8F7DC" stroke-width="2"/></g>`+
 `<circle cx="${tx.toFixed(1)}" cy="${ty.toFixed(1)}" r="5" fill="${PAL.menta}" stroke="#fff" stroke-width="1.5"/><text x="${(tx+8).toFixed(1)}" y="${(ty+16).toFixed(1)}" font-size="12" font-weight="700" fill="#fff">${d.ciudad||''}</text>`+
 `<circle cx="${sx.toFixed(1)}" cy="${sy.toFixed(1)}" r="7" fill="${PAL.coral}"/>${ondas}`+
 `<text x="214" y="112" font-size="38" font-weight="800" fill="${PAL.coral}">M${f1(s.mag,1)}</text><text x="216" y="140" font-size="15" fill="${PAL.texto}">a ${f1(s.km,0)} km</text><text x="216" y="162" font-size="15" fill="${PAL.texto}">al ${s.rumbo||''}</text>`+
 `<text x="216" y="184" font-size="12.5" fill="${PAL.suave}">prof. ${f1(s.prof,0)} km</text><text x="216" y="206" font-size="12.5" fill="${PAL.suave}">${s.hace||''}</text>`;
 return tarjeta('Sismo cerca de la costa',(s.lugar||'').slice(0,46),c,PAL.coral,PAL.ambar,grad(k+'o','#1C4E80','#0F2A4A')+grad(k+'t','#2D6A4F','#1B4332',0));}
// 10. Marea de hoy: curva suave entre pleamares y bajamares
function cMarea(d){const M=d.mareas||[];if(M.length<2)return'';const k='m'+N,x0=26,x1=334,yT=100,yB=192,t0=M[0][0],t1=M[M.length-1][0],hs=M.map(m=>m[1]),lo=Math.min(...hs)-0.2,hi=Math.max(...hs)+0.2;
 const X=t=>x0+(t-t0)/(t1-t0)*(x1-x0),Y=h=>yB-(h-lo)/(hi-lo)*(yB-yT),pts=[];
 for(let i=0;i<M.length-1;i++)for(let j=0;j<12;j++){const f=j/12,t=M[i][0]+(M[i+1][0]-M[i][0])*f,h=M[i][1]+(M[i+1][1]-M[i][1])*(1-Math.cos(Math.PI*f))/2;pts.push([X(t),Y(h)]);}
 pts.push([X(t1),Y(M[M.length-1][1])]);const l=suave(pts);let c=`<path d="${l} L${x1},${yB+14} L${x0},${yB+14} Z" fill="url(#${k}a)"/><path d="${l}" fill="none" stroke="url(#${k}c)" stroke-width="3.5" stroke-linecap="round"/>`;
 M.forEach(m=>{const x=X(m[0]),y=Y(m[1]),hh=new Date(m[0]*1000).toISOString().substr(11,5);c+=`<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="5" fill="${m[2]?PAL.cielo:PAL.violeta}"/><text x="${Math.min(296,Math.max(64,x)).toFixed(1)}" y="${(m[2]?y-12:y+24).toFixed(1)}" text-anchor="middle" font-size="11.5" fill="${PAL.texto}">${hh} · ${f1(m[1],2)} m</text>`;});
 let sub='Pleamares y bajamares de hoy';
 if(d.ahora!=null&&d.ahora>=t0&&d.ahora<=t1){let i=0;while(i<M.length-2&&M[i+1][0]<d.ahora)i++;const f=(d.ahora-M[i][0])/(M[i+1][0]-M[i][0]),h=M[i][1]+(M[i+1][1]-M[i][1])*(1-Math.cos(Math.PI*f))/2,x=X(d.ahora),y=Y(h);
  c+=`<circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="14" fill="${PAL.sol}" opacity=".25"/><circle cx="${x.toFixed(1)}" cy="${y.toFixed(1)}" r="7" fill="${PAL.sol}" stroke="#141C38" stroke-width="2"/>`;
  sub=`Ahora ${f1(h,1)} m (punto amarillo), ${M[i+1][1]>M[i][1]?'subiendo':'bajando'}`;}
 return tarjeta('Marea en '+(d.ciudad||''),sub,c,PAL.cielo,PAL.azul,grad(k+'a',PAL.cielo,PAL.azul,1,.45,.02)+grad(k+'c',PAL.cielo,PAL.violeta,0));}
function tablero(d){N=0;return [cAhora,cHoras,cDolar,cCacao,cMarea,cViento,cUV,cSol,cEcon,cSismo].map(f=>{try{return f(d)}catch(e){return''}}).filter(x=>x).join('');}
if(typeof module!=='undefined')module.exports={tablero};
else{async function cargar(){const g=document.getElementById('graf');if(!g)return;try{const r=await fetch('/datos.json',{cache:'no-store'});g.innerHTML=tablero(await r.json());}catch(e){g.innerHTML='<p>No se pudieron leer los datos.</p>';}}
 cargar();setInterval(cargar,60000);}
)JS";
