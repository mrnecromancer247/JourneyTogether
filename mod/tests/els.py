import gzip,re,subprocess,time,sys
def ids(lv,ty):
    t=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz'%lv,'rb').read()).decode('latin1')
    return {m[1]:(m[2].split('|')[-1],re.sub(r'\s+',' ',m[0])) for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "%s".*?(?=ObjectName|\Z)'%ty,t,re.S)}
def ptrs(n,I):
    I=list(I); subprocess.run(['sh','lua.sh',str(n),'@ptr '+' '.join(I)]); time.sleep(.8); t=open('D:/DEV/JourneyTogether/runtime/journey%d.log'%n,encoding='utf8',errors='replace').read(); r={}
    for i in I:
        m=re.findall(r'\[ptr\] %s (\w+)'%i,t)
        if m and int(m[-1],16): r[i]=int(m[-1],16)
    return r
