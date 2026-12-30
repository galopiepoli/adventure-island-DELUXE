"""Static recompilation for the European CNROM board. Run from project root."""
from pathlib import Path
import hashlib, sys, re, collections

out = Path("generated")
out.mkdir(exist_ok=True)
rom = Path(sys.argv[1]).read_bytes()
if hashlib.sha256(rom).hexdigest() != "540ae932219bb24f4b290c80e7e87ea33e9c8305704229b2aad02dc5e517ad11":
    sys.exit("Este traductor requiere el archivo europeo original exacto (ver ANALISIS.md).")
prg = bytes(32768) + rom[16:32784]
def word(i):
    return prg[i] | prg[i+1] << 8

# Use the original definitions as a machine-readable addressing/operation table.
ops = {}
branches = dict(Bcc='!flags.c', Bcs='flags.c', Beq='!(flags.nz & 255)',
                Bne='flags.nz & 255', Bmi='flags.nz & 384', Bpl='!(flags.nz & 384)',
                Bvs='flags.v', Bvc='!flags.v')
for kind,args in re.findall(r'^\s*NES_([IRWAC_]{5})\(\s*(\w+,.*?0x[0-9A-F]{2})\s*\)',
                            Path('core/NstCpu.cpp').read_text(),re.M):
    parts = [s.strip() for s in args.split(',')]
    op = parts[0]
    mode = parts[1] if len(parts)==3 else ''
    if op in branches: mode = 'Rel'
    if op in ('JmpAbs','JmpInd','Jsr'): mode = 'Target'
    if op=='Nop': mode=''
    n = 1 if not mode else 3 if mode.startswith('Abs') or mode=='Target' else 2
    ops[int(parts[-1],16)] = (op,mode,n,kind)

# The game pushes the stored address and executes RTS, which adds one.
todo = [word(0xfffa),word(0xfffc),word(0xfffe)]
for table,count in [(0x8efe,72),(0x8f8e,72),(0x9431,4),(0x94ae,4),
                    (0xa8a0,11),(0xc52c,40),(0xc95d,14)]:
    todo.extend(word(table+2*i)+1 for i in range(count))
todo.extend((prg[i]<<8)+prg[i+8]+1 for i in range(0xbd65,0xbd6d))
todo.extend(prg[0xc2e8+i]+256*prg[0xc2ed+i]+1 for i in range(5))  # metasprites
code = {}
while todo:
    p = todo.pop()
    if p in code: continue
    assert 0x8000 <= p <= 0xffff, hex(p)
    k = prg[p]
    op,mode,n,kind = ops[k]
    arg = word(p+1) if n==3 else prg[p+1] if n==2 else 0
    if mode=='Rel': arg = p+2+((arg+128)%256-128)
    assert op not in ('JmpInd','Jam','Brk'), (hex(p),op)
    code[p] = k,op,mode,n,arg,kind
    if mode in ('Rel','Target'): todo.append(arg)
    # Two calls pop the return address to index inline tables. Other sites
    # unconditionally branch over embedded data (flags set immediately before).
    if op not in ('JmpAbs','Rti','Rts') and p not in (0x942e,0x94ab,0x9dde,0xa733,0xa960):
        todo.append(p+n)

def label(op,mode):
    return 'ai_'+op+('_'+mode if mode else '')

def implementation(k,op,mode,n,kind):
    if mode=='Rel': return 'aiBranch('+branches[op]+', v);'
    if op=='JmpAbs': return 'busData = busDataInternal = v >> 8; pc = v; cycles.count += cycles.clock[2];'
    if op=='Jsr': return 'aiCall(v);'
    if op=='Nop': return 'ImpliedDummyRead(); cycles.count += cycles.clock[0];'
    if kind=='I____': return op+'();'
    if kind=='IRA__': return 'ImpliedDummyRead(); cycles.count += cycles.clock[0]; a = '+op+'(a);'
    if mode=='Imm': return 'cycles.count += cycles.clock[1]; '+op+'(v);'
    zpg = mode.startswith('Zpg')
    if zpg:
        addr = {'Zpg':'v','ZpgX':'(v+x)&255','ZpgY':'(v+y)&255'}[mode]
        ticks = (2 if mode=='Zpg' else 3)+(2 if kind=='IRW__' else 0)
        setup = f'const uint dst = {addr}; cycles.count += cycles.clock[{ticks}]; '
        read,write = 'PeekRam(dst)','PokeRam'
    else:
        setup = f'const uint dst = ai{mode}(v, {"false" if kind=="IR___" else "true"}); '
        read,write = 'aiRead(dst)','StoreMem'
    if kind=='IR___': return setup+op+'('+read+');'
    if kind=='I_W__': return setup+write+'(dst, '+op+'());'
    if kind=='IRW__':
        return setup+'const uint old = '+read+'; '+('' if zpg else 'StoreMem(dst,old); ')+write+'(dst, '+op+'(old));'
    raise ValueError((op,mode,kind))

names = {0x8000:'Arranque PAL',0x807e:'Preparación de partida',0x8dc9:'Tabla de objetos',
         0x92ab:'Comportamiento por tipo',0x92b4:'Despacho por estado',
         0xb706:'Interrupción vertical',0xb755:'Espera de cuadro',
         0xc506:'Lectura del mando',0xb817:'Banco de gráficos CNROM',0xc681:'Efectos de sonido',
         0xc8be:'Secuenciador de música',0xc95d:'Comandos de música'}
pages = collections.defaultdict(list)
for p in sorted(code): pages[p>>8].append(p)
with (out/'declarations.inc').open('w') as decl, (out/'instructions.inc').open('w') as f:
    for k in sorted(set(val[0] for val in code.values())):
        op,mode,n,kind = ops[k]
        func = label(op,mode)
        signature = func+'(uint next'+(', uint v' if n>1 else '')+')'
        print('void '+signature+';',file=decl)
        print('void Cpu::'+signature+' {',file=f)
        print(f'    aiStart(0x{k:02X}, next);',file=f)
        if mode=='Imm':print('    busData = busDataInternal = v;',file=f)
        print('    '+implementation(k,op,mode,n,kind)+'\n}',file=f)
    for page in pages: print(f'void page{page:02X}();',file=decl)

with (out/'Island.cpp').open('w') as f, (out/'listing.txt').open('w') as listing:
    def emit(s):print(s,file=f)
    emit('// Generated from the uploaded cartridge by tools/translate.py')
    emit('#include "NstCpu.hpp"\n#include <stdexcept>\n#include <cstdio>\nnamespace Nes { namespace Core {')
    emit('[[noreturn]] static void missing(unsigned address) { char msg[64]; std::snprintf(msg,sizeof msg,"PC sin traducir $%04X",address); throw std::runtime_error(msg); }')
    emit('void Cpu::island() {\n    switch(pc >> 8) {')
    for page in pages: emit(f'    case 0x{page:02X}: return page{page:02X}();')
    emit('    default: missing(pc);\n    }\n}')
    for page,points in pages.items():
        emit(f'\nvoid Cpu::page{page:02X}() {{\n    switch(pc) {{')
        for idx,p in enumerate(points):
            k,op,mode,n,arg,kind = code[p]
            if p in names: emit('    // '+names[p])
            param = f', 0x{arg:02X}' if n>1 else ''
            print(f'{p:04X}  {prg[p:p+n].hex(" "):<9} {op:7} {mode:7}'+(f' ${arg:02X}' if n>1 else ''),file=listing)
            emit(f'    case 0x{p:04X}:')
            if p == 0xb759:
                # PAL idle loop LDA $0B / BNE $B759. Keep the final iteration
                # for the normal bus, flag and interrupt polling semantics.
                emit("""#ifdef AID_PS2
        if (ram.mem[11] && cycles.count < cycles.round) {
            const auto loop = cycles.clock[5];
            const auto n = (cycles.round - cycles.count) / loop;
            if (n > 1) cycles.count += (n - 1) * loop;
        }
#endif""")
            if p in (0xa966,0xa981,0xa6cf,0x82a8,0x80dd,0x80e0,0x87f6,0x8814,0xad06,0x8e8e,0x929e,0x8e91,
                     0x8ed3,0x8ed7,0xc4bb,0x8eda,0x80ef,0x9b57):
                emit('#ifndef __ANDROID__')
                emit(f'        if (onSite) {{ onSite(gameContext,pc,a,x,y,pc); if(pc!=0x{p:04X}) return; }}')
                emit('#endif')
            if p in (0x8071,0x809a,0x811c,0x8135,0x8154,0x819c,0x8872,0x8940,0xaf13,0xb71e,0xb739,0x80bb,0x80da,0xbcab,
                     0xc48b,0xc4a9,0xc373,0xbd75,0xbbb6,0x8d10,0x8d65,0xbb6c,0x809c,
                     0xba65,0xba6e,0xba8f,0x99e4,0xa8fa,0xbf51,0xbd0d,
                     0xc0bf,0xBC41,0x824c,0x99de,0x9bd7,0x9a66,0x8cf0,0x80a4,0x80c4,0x89ea):
                emit(f'        if (onSite) {{ onSite(gameContext,pc,a,x,y,pc); if(pc!=0x{p:04X}) return; }}')
            emit(f'        {label(op,mode)}(0x{p+n:04X}{param});')
            if mode in ('Rel','Target') or op in ('Rts','Rti') or points[idx+1:idx+2] != [p+n]:
                emit('        return;')
            else:
                emit('        if (cycles.count >= cycles.round) return;')
                emit('        [[fallthrough]];')
        emit('    default: missing(pc);\n    }\n}')
    emit('}}')
print(len(code),'instrucciones,',len({i for p,v in code.items() for i in range(p,p+v[3])}),'bytes de código')
