"""Build a compact read-only UTF-8 dictionary index from the existing ECDICT assets.
The native client opens it on demand and binary searches offsets; no Python runtime
or model process is started on a matching word. Generated corpus remains local.
"""
from pathlib import Path
import gzip, struct, sys, os

root=Path(sys.argv[1])
inputs=[root/n for n in ("offline_words.tsv.gz","word_details.tsv.gz","reverse_words.tsv.gz")]
def rows(path):
    with gzip.open(path,"rt",encoding="utf-8") as f:
        for line in f:
            yield line.rstrip("\r\n").split("\t")
details={r[0]:r[1] for r in rows(inputs[1]) if len(r)>1}
items={}
for r in rows(inputs[0]):
    if len(r)<3 or not r[0] or not r[2]: continue
    meaning=r[2]
    detail=details.get(r[0],"")
    if detail and detail!=meaning: meaning+="\r\n\r\n"+detail.replace("\\n","\r\n")
    value=("  /"+r[1]+"/" if r[1] else "")+"\r\n\r\n"+meaning
    items[r[0].encode("utf-8")]=value.encode("utf-8")
for r in rows(inputs[2]):
    if len(r)>1 and r[0] and r[1]:
        items[r[0].encode("utf-8")]=("\r\n\r\n"+r[1]).encode("utf-8")
entries=sorted(items.items())
header=8+4*(len(entries)+1)
offsets=[header]; records=[]
for k,v in entries:
    record=struct.pack("<I",len(k))+k+v
    records.append(record);offsets.append(offsets[-1]+len(record))
if offsets[-1]>=2**32: raise ValueError("index too large")
dest=root/"native_dictionary.nsd";tmp=root/"native_dictionary.nsd.tmp"
with tmp.open("wb") as f:
    f.write(b"NSD1"+struct.pack("<I",len(entries)))
    f.write(struct.pack("<"+"I"*len(offsets),*offsets))
    for r in records:f.write(r)
os.replace(tmp,dest)
print(f"{len(entries)} entries, {dest.stat().st_size} bytes")
