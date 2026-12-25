"""FILANDA binary test. Requires pip install pyelftools unicorn.
Loads ELF segments, applies relocations, calls real OSC code on a virtual CPU.
This exercises the compiled binary, not a Korg loader or host.
"""
import math
from struct import unpack,pack
from elftools.elf.elffile import ELFFile
from unicorn import Uc,UC_ARCH_ARM,UC_MODE_THUMB,UC_MODE_MCLASS
from unicorn.arm_const import *
u=Uc(UC_ARCH_ARM,UC_MODE_THUMB|UC_MODE_MCLASS)
u.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M7)
u.reg_write(UC_ARM_REG_C1_C0_2,0xf<<20)
u.reg_write(UC_ARM_REG_FPEXC,1<<30)
base=0x20000000
u.mem_map(base,0x40000)
from pathlib import Path
package = Path("Filanda.nts1mkiiunit")
if not package.exists(): package = Path("../unita/filanda.nts1mkiiunit")
with package.open("rb") as f:
    e=ELFFile(f)
    assert e.header.e_machine=="EM_ARM" and e.header.e_type=="ET_DYN"
    assert e.header.e_flags&1024 and e.num_segments()==5
    top=0
    for seg in e.iter_segments():
        if seg.header.p_type!="PT_LOAD":continue
        pos=seg.header.p_vaddr
        u.mem_write(base+pos,seg.data())
        top=max(top,pos+seg.header.p_memsz)
    assert top < 48*1024
    dyn=e.get_section_by_name(".dynsym")
    syms={s.name:s.entry.st_value for s in dyn.iter_symbols() if s.name.startswith("unit_")}
    assert len(syms)==18 and all((v&1) for k,v in syms.items() if k!="unit_header")
    assert not [s for s in dyn.iter_symbols() if s.name and s.entry.st_shndx=="SHN_UNDEF"]
    h=e.get_section_by_name(".unit_header")
    assert unpack("<6I",h.data()[:24])==(408,0x504,0x20000,0x4d545854,0x46494c41,0x100)
    assert h.data()[24:32]==b"FILANDA\0" and h.header.sh_addr==syms["unit_header"]
    assert h.data()[52]==5
    assert e.get_section_by_name(".rel.plt") is None
    r=e.get_section_by_name(".rel.dyn")
    if r:
        for i in r.iter_relocations():
            assert i.entry.r_info_type==23
            p=base+i.entry.r_offset
            u.mem_write(p,pack('<I',base+unpack('<I',u.mem_read(p,4))[0]))
    print('ELF OK, %d bytes mapped, 17 callbacks + header'%top)
stop=base+0x20000
desc=stop+0x100
buf=stop+0x1000
def call(name,*args):
    for i,a in enumerate(args):u.reg_write(UC_ARM_REG_R0+i,a&0xffffffff)
    u.reg_write(UC_ARM_REG_SP,base+0x3fff0)
    u.reg_write(UC_ARM_REG_LR,stop|1)
    u.emu_start(base+syms['unit_'+name],stop,count=3000000)
    assert u.reg_read(UC_ARM_REG_PC)==stop,name
    return u.reg_read(UC_ARM_REG_R0)
def audio(n=48):
    call('render',0,buf,n)
    values=unpack('<%df'%n,u.mem_read(buf,n*4))
    assert all(math.isfinite(x) and abs(x)<=1 for x in values)
    return list(values)
for sr in [44100,48000]:
    u.mem_write(desc,pack('<IIIHBB',0x504,0x20000,sr,48,2,1))
    assert (call('init',desc)==0)==(sr==48000)
assert [call('get_param_value',i) for i in range(5)]==[512,550,20,40,85]
for x,want in [(0,'8'),(340,'8'),(341,'8-4'),(682,'8-4'),(683,'4'),(1023,'4')]:
    p=call('get_param_str_value',0,x)
    assert bytes(u.mem_read(p,len(want)+1))==want.encode()+b'\0'
assert max(map(abs,audio()))==0
call('set_param_value',2,0)
call('set_param_value',3,0)
for n in (48,51,53,55,57,59):call('note_on',n,100)
for b in (8192,0,16383,8192):
    call('pitch_bend',b)
    z=[x for j in range(20) for x in audio()]
    assert max(map(abs,z))>.001
call('note_off',48)
for n in (51,53,55,57,59):call('note_on',n,0)
for j in range(510):audio()
assert max(map(abs,audio()))<.001
call('note_on',60,127)
for j in range(16):audio()
assert max(map(abs,audio()))>.001
call('all_note_off')
assert max(map(abs,audio()))==0
call('suspend')
call('resume')
call('reset')
call('teardown')
print('PASS Cortex-M7 emulation, init, registers, 6 notes, bend, release, velocity 0, panic and lifecycle')
