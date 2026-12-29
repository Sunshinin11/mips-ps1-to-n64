// traco do que o processador executou, para ordem.py. Precisa do ares-64 (HailToDodongo) com ARES_ENABLE_DEBUG_TOOLS
// uso: ares-test traco.js ROM SAIDA INICIO DURACAO ["TEMPO:BOTAO[:SEGURA] ..."]   (segundos)
const [rom, sai, ini, dur, rot = ""] = ares.args;
ares.setHomebrew(true); ares.setRenderer("none"); ares.loadRom(rom); ares.resume();
const c = ares.controller(1), P = rot.split(" ").filter(x => x).map(x => x.split(":")); let t = 0;
while (t < +ini) { for (const p of P) { if (!p.f && t >= +p[0]) { c.hold(p[1]); p.f = 1; } else if (p.f === 1 && t >= +p[0] + +(p[2] || 0.3)) { c.release(p[1]); p.f = 2; } } ares.wait(0.1); t = Math.round((t + 0.1) * 10) / 10; }
ares.cpuTraceStart(sai, { maxBytes: 2 ** 31 }); ares.wait(+dur); const s = ares.cpuTraceStop(); console.log(`traco: ${s.instructions} instrucoes, ${s.fills} recargas do cache de codigo`);
