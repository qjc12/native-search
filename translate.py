import sys, pathlib, re, os, gzip
ROOT=pathlib.Path(__file__).resolve().parent

def entry(name,key):
    p=ROOT/name
    if not p.is_file(): return None
    with gzip.open(p,"rt",encoding="utf-8") as f:
        for line in f:
            parts=line.rstrip("\r\n").split("\t")
            if parts[0]==key: return parts
    return None

def dictionary(text):
    if re.fullmatch(r"[A-Za-z][A-Za-z'-]{0,80}",text):
        key=text.lower()
        row=entry("offline_words.tsv.gz",key)
        if row and len(row)>=3:
            detail=entry("word_details.tsv.gz",key)
            meaning=row[2]
            if detail and len(detail)>1 and detail[1] and detail[1] != row[2]: meaning+="\n\n"+detail[1].replace("\\n","\n")
            return (text+("  /"+row[1]+"/" if row[1] else "")+"\n\n"+meaning).strip()
    if re.fullmatch(r"[\u3400-\u9fff]{1,12}",text):
        row=entry("reverse_words.tsv.gz",text)
        if row and len(row)>1:return text+"\n\n"+row[1]
    return None

def main():
    text=sys.stdin.buffer.read(16384).decode("utf-8").strip()
    if not text: raise ValueError("empty input")
    result=None if '--skip-dictionary' in sys.argv[1:] else dictionary(text)
    if result:
        sys.stdout.buffer.write(("OK\n"+result.replace("\n","\r\n")).encode("utf-8"))
        return
    import ctranslate2, sentencepiece
    han=len(re.findall(r"[\u3400-\u9fff]",text))
    latin=len(re.findall(r"[A-Za-z]",text))
    pair="zh_en" if han and han*2>=latin else "en_zh"
    model=ROOT/("translate-"+pair+"-1_9")
    os.chdir(model)
    sp=sentencepiece.SentencePieceProcessor(model_file="sentencepiece.model")
    translator=ctranslate2.Translator("model",device="cpu",compute_type="int8",inter_threads=1,intra_threads=4)
    blocks=re.split(r"(?<=[。！？!?])\s*|(?<=[.])\s+|\n+",text)
    lines=[]
    for block in blocks:
        if not block.strip(): continue
        tokens=sp.encode(block.strip(),out_type=str)
        for i in range(0,len(tokens),180):
            res=translator.translate_batch([tokens[i:i+180]],beam_size=3,max_decoding_length=256)
            lines.append(sp.decode(res[0].hypotheses[0]).replace("\u2581"," ").replace("\u00a0"," "))
    result=(" " if pair=="zh_en" else "").join(lines).strip()
    if not result: raise ValueError("empty translation")
    sys.stdout.buffer.write(("OK\n"+result.replace("\n","\r\n")).encode("utf-8"))
if __name__=="__main__":
    try: main()
    except Exception as e:
        sys.stdout.buffer.write(("ERR\n"+type(e).__name__+": "+str(e)).encode("utf-8",errors="replace"))
        sys.exit(1)
