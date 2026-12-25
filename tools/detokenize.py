"""Convert a tokenized GW-BASIC program into UTF-8 text.

Strings and remarks are decoded as CP949.

usage: detokenize.py INPUT.bas OUTPUT.txt
"""
import struct,sys
d=open(sys.argv[1],'rb').read()
T={}
def seq(s,w):
    for i,x in enumerate(w.split()):
        if x!='?':T[s+i]=x
seq(0x81,"END FOR NEXT DATA INPUT DIM READ LET GOTO RUN IF RESTORE GOSUB RETURN REM STOP PRINT CLEAR LIST NEW ON WAIT DEF POKE CONT ? ? OUT LPRINT LLIST ? WIDTH ELSE TRON TROFF SWAP ERASE EDIT ERROR RESUME DELETE AUTO RENUM DEFSTR DEFINT DEFSNG DEFDBL LINE WHILE WEND CALL ? ? ? WRITE OPTION RANDOMIZE OPEN CLOSE LOAD MERGE SAVE COLOR CLS MOTOR BSAVE BLOAD SOUND BEEP PSET PRESET SCREEN KEY LOCATE ? TO THEN TAB( STEP USR FN SPC( NOT ERL ERR STRING$ USING INSTR ' VARPTR CSRLIN POINT OFF INKEY$")
seq(0xE6,"> = < + - * / ^ AND OR XOR EQV IMP MOD \\")
F={}
for i,x in enumerate("LEFT$ RIGHT$ MID$ SGN INT ABS SQR RND SIN LOG EXP COS TAN ATN FRE INP POS LEN STR$ VAL ASC CHR$ PEEK SPACE$ OCT$ HEX$ LPOS CINT CSNG CDBL FIX PEN STICK STRIG EOF LOC LOF".split()):F[0x81+i]=x
FD={0x81+i:x for i,x in enumerate("CVI CVS CVD MKI$ MKS$ MKD$".split())}
FE={0x81+i:x for i,x in enumerate("FILES FIELD SYSTEM NAME LSET RSET KILL PUT GET RESET COMMON CHAIN DATE$ TIME$ PAINT COM CIRCLE DRAW PLAY TIMER ERDEV IOCTL CHDIR MKDIR RMDIR SHELL ENVIRON VIEW WINDOW PMAP PALETTE LCOPY CALLS".split())}
def mbf(b):
    e=b[-1]
    if e==0:return "0"
    n=int.from_bytes(b[:-1],'little');bits=8*(len(b)-1)
    s=n>>(bits-1);n|=1<<(bits-1)
    v=n/2**bits*2.0**(e-128)
    return ("-" if s else "")+("%.7g"%v if len(b)==4 else "%.16g#"%v)
p=1;out=[]
while True:
    nx=struct.unpack_from('<H',d,p)[0]
    if nx==0:break
    ln=struct.unpack_from('<H',d,p+2)[0];p+=4;o='';q=False;data=False
    while True:
        c=d[p]
        if c==0:p+=1;break
        if q or (data and c!=0x3a) :
            if c==0x22:q=not q
            if c>=0x80:
                try:o+=d[p:p+2].decode('cp949');p+=2;continue
                except Exception:o+='<%02X>'%c;p+=1;continue
            o+=chr(c) if c>=32 else '<%02X>'%c;p+=1;continue
        data=False
        if c==0x22:q=True;o+='"';p+=1
        elif c==0x0b:o+='&O%o'%struct.unpack_from('<H',d,p+1)[0];p+=3
        elif c==0x0c:o+='&H%X'%struct.unpack_from('<H',d,p+1)[0];p+=3
        elif c in(0x0d,0x0e):o+=str(struct.unpack_from('<H',d,p+1)[0]);p+=3
        elif c==0x0f:o+=str(d[p+1]);p+=2
        elif 0x11<=c<=0x1b:o+=str(c-0x11);p+=1
        elif c==0x1c:o+=str(struct.unpack_from('<h',d,p+1)[0]);p+=3
        elif c==0x1d:o+=mbf(d[p+1:p+5]);p+=5
        elif c==0x1f:o+=mbf(d[p+1:p+9]);p+=9
        elif c==0x3a and d[p+1]==0xa1:o+='ELSE';p+=2
        elif c==0x3a and d[p+1:p+3]==b'\x8f\xd9':
            o+="'";p+=3
            e=d.index(0,p);o+=d[p:e].decode('cp949','replace');p=e
        elif c==0xb1 and d[p+1]==0xe9:o+='WHILE';p+=2
        elif c in(0xfd,0xfe,0xff):
            t={0xfd:FD,0xfe:FE,0xff:F}[c];o+=t.get(d[p+1],'<%02X%02X>'%(c,d[p+1]));p+=2
        elif c>=0x80:
            o+=T.get(c,'<%02X>'%c);p+=1
            if c==0x84:data=True
            if c==0x8f:
                e=d.index(0,p);o+=d[p:e].decode('cp949','replace');p=e
        else:o+=chr(c) if c>=32 else '<%02X>'%c;p+=1
    out.append('%d %s'%(ln,o))
open(sys.argv[2],'w',encoding='utf-8').write('\n'.join(out)+'\n')
print(len(out),p,len(d),d[p:p+20])
