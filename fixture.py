import struct
from zipfile import ZipFile, ZIP_DEFLATED
with ZipFile('build/fixture.o2r','w',ZIP_DEFLATED) as z:
    for order in ('<','>'):
        data=struct.pack(order+'4xII52xI',0x50415453,0,5)
        for x,y in [(-50,1),(20,2),(30,4),(50,1)]:
            data+=struct.pack(order+'hhhH',x,0,y,300)
        data+=struct.pack(order+'hhhH',-32768,-32768,-32768,0)
        z.writestr('tracks/test'+order,data)
    z.writestr('tracks/truncated',data[:-1])
    for order in ('<','>'):
        data=struct.pack(order+'4xII52xI',0x43565458 if order=='<' else 0x4f565458,0,1)
        data+=struct.pack(order+('hhhhh4B' if order=='<' else 'hhh2xhh4B'),-999,42,800,0,0,64,127,0,255)
        z.writestr('models/tracks/example/vertex'+order,data)
