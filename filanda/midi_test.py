from mido import Message,MetaMessage,MidiFile,MidiTrack
m=MidiFile(type=0,ticks_per_beat=480)
t=MidiTrack();m.tracks.append(t)
t.append(MetaMessage('set_tempo',tempo=500000))
last=0
def emit(sec,msg):
 global last
 msg.time=round(960*sec)-last
 assert msg.time>=0
 last+=msg.time
 t.append(msg)
def notes(sec,ns,v=90,zero=False):
 for n in ns:emit(sec,Message('note_on' if v or zero else 'note_off',note=n,velocity=v))
notes(0,[48,51,53,55,57,59]);notes(2,[55],0);notes(4,[48,51,53,57,59],0,True)
notes(6,[50,57,60,64,65]);notes(9,[50,64,65],0);notes(9,[46,53,62]);notes(12,[46,53,57,60,62],0)
notes(14,[57])
for sec,b in [(15,-8192),(16,0),(17,8191),(18,0)]:emit(sec,Message('pitchwheel',pitch=b))
notes(19,[57],0)
for sec,v in [(21,127),(24,0)]:
 emit(sec,Message('control_change',control=64,value=v))
 if v:notes(21,[50,57,64]);notes(22,[50,57,64],0)
emit(26,MetaMessage('end_of_track'))
m.save('Filanda-test.mid')
held=set()
for e in MidiFile('Filanda-test.mid'):
 if e.type=='note_on' and e.velocity:held.add(e.note)
 elif e.type in ['note_on','note_off']:held.remove(e.note)
assert not held
