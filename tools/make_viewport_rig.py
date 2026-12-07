#!/usr/bin/env python3
"""Create a deterministic rigged GLB plus core PBR/alpha test materials."""
import json
import math
import struct
import sys
import zlib
from pathlib import Path

binbytes = bytearray()
views, access = [], []


def add(data):
    binbytes.extend(bytes((-len(binbytes)) % 4))
    views.append(dict(buffer=0, byteOffset=len(binbytes), byteLength=len(data)))
    binbytes.extend(data)
    return len(views)-1


def values(data, shape, kind=5126, normalized=False):
    a = dict(SCALAR=1,VEC2=2,VEC3=3,VEC4=4,MAT4=16)[shape]
    code = {5126:'f',5123:'H',5121:'B'}[kind]
    entry = dict(bufferView=add(struct.pack('<'+code*len(data),*data)),componentType=kind,type=shape,count=len(data)//a)
    if normalized:
        entry['normalized'] = True
    if shape in ('SCALAR','VEC3') and kind == 5126:
        entry['min'] = [min(data[i::a]) for i in range(a)]
        entry['max'] = [max(data[i::a]) for i in range(a)]
    access.append(entry)
    return len(access)-1


def png(pixel):
    def chunk(key, data):
        return struct.pack('>I',len(data))+key+data+struct.pack('>I',zlib.crc32(key+data))
    rows = b''.join(b'\0'+bytes(c for x in range(64) for c in pixel(x,y)) for y in range(64))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',64,64,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(rows))+chunk(b'IEND',b'')


images = [dict(bufferView=add(png(p)),mimeType='image/png') for p in [
    lambda x,y:(240,145,42,255 if x%16>2 and y%16>2 else 0),
    lambda x,y:(130,124+(x//16)*31,25+(y//16)*50,255),
    lambda x,y:(128+int(54*math.sin(x/64*math.tau*4)),128+int(35*math.sin(y/64*math.tau*3)),238,255),
    lambda x,y:(23,168 if (x//8+y//8)%2 else 34,242,255),
]]
pos = values([-.62,.15,0,.62,.15,0,-.62,.77,0,.62,.77,0,-.62,1.40,0,.62,1.40,0],'VEC3')
uv = values([0,1,1,1,0,.5,1,.5,0,0,1,0],'VEC2')
uv1 = values([0,1,1,1,0,.5,1,.5,0,0,1,0],'VEC2')
norm = values([0,0,1]*6,'VEC3')
tangent = values([1,0,0,1]*6,'VEC4')
col = values([255,242,249,255]*4+[208,255,255,226]*2,'VEC4',5121,True)
idx = values([0,1,2,1,3,2,2,3,4,3,5,4],'SCALAR',5123)
joint = values([0,1,0,0]*6,'VEC4',5121)
weight = values([255,0,0,0]*2+[128,127,0,0]*2+[0,255,0,0]*2,'VEC4',5121,True)
morph = values([0]*12+[0,0,.46]*2,'VEC3')
identity = [1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1]
ib = values(identity+identity[:13]+[-.77,0,1],'MAT4')
time = values([0,.5,1,1.5,2],'SCALAR')
quat = lambda a: [0,0,math.sin(a/2),math.cos(a/2)]
turn = values(sum([quat(a) for a in [0,.8,0,-.8,0]],[]),'VEC4')
lift = values([0]*3+[0,.11,0]+[0]*3+[0,.11,0]+[0]*3,'VEC3')
cubes = values([0,0,0, 0,1,0, 0,0,0, 0,.6,0, 0,0,0],'SCALAR')
clear = values([-.96,.3,.24,-.34,.3,.24,-.96,1.04,.24,-.34,1.04,.24],'VEC3')
glassUv = values([0,1,1,1,0,0,1,0],'VEC2')
clearIdx = values([0,1,2,1,3,2],'SCALAR',5123)
doc = dict(
 asset=dict(version='2.0',generator='SpatialUI original Rig Prism fixture'),scene=0,scenes=[dict(nodes=[0])],
 images=images,textures=[dict(source=i,sampler=0) for i in range(len(images))],
 samplers=[dict(wrapS=33648,wrapT=33071,magFilter=9729)],
 nodes=[dict(name='Rig Prism',children=[1,2,4]),dict(name='Weighted specimen',mesh=0,skin=0),
        dict(name='Root joint',children=[3]),dict(name='Tip hinge',translation=[0,.77,0]),dict(name='Tinted front plate',mesh=1)],
 skins=[dict(name='Two-joint hinge',joints=[2,3],skeleton=2,inverseBindMatrices=ib)],
 materials=[
    dict(name='Cutout brushed signal foil',alphaMode='MASK',alphaCutoff=.48,doubleSided=True,
         pbrMetallicRoughness=dict(baseColorTexture=dict(index=0,texCoord=1,extensions={'KHR_texture_transform':dict(scale=[1.5,1],rotation=.11)}),
                                   metallicRoughnessTexture=dict(index=1), metallicFactor=.68,roughnessFactor=.79),
         normalTexture=dict(index=2,scale=.72),occlusionTexture=dict(index=1,strength=.43),
         emissiveFactor=[.02,.18,.24],emissiveTexture=dict(index=3),
         extensions={'KHR_materials_clearcoat':dict(clearcoatFactor=.32,clearcoatRoughnessFactor=.2),
                     'KHR_materials_emissive_strength':dict(emissiveStrength=1.75),
                     'KHR_materials_anisotropy':dict(anisotropyStrength=.45,anisotropyRotation=.25),
                     'KHR_materials_iridescence':dict(iridescenceFactor=.33,iridescenceIor=1.38),
                     'KHR_materials_sheen':dict(sheenColorFactor=[.08,.08,.17],sheenRoughnessFactor=.45)}),
    dict(name='Blended cyan plate',alphaMode='BLEND',doubleSided=True,
         pbrMetallicRoughness=dict(baseColorFactor=[.06,.64,.88,.53],metallicFactor=.04,roughnessFactor=.12),
         extensions={'KHR_materials_ior':dict(ior=1.42),'KHR_materials_transmission':dict(transmissionFactor=.25),'KHR_materials_volume':dict(thicknessFactor=.25,attenuationDistance=1.7,attenuationColor=[.4,.8,.9])}),
    dict(name='Unlit magenta variant',doubleSided=True,pbrMetallicRoughness=dict(baseColorFactor=[.7,.12,.38,1]),
         extensions={'KHR_materials_unlit':{}})],
 meshes=[dict(weights=[0],primitives=[dict(attributes=dict(POSITION=pos,NORMAL=norm,TANGENT=tangent,TEXCOORD_0=uv,TEXCOORD_1=uv1,
                     COLOR_0=col,JOINTS_0=joint,WEIGHTS_0=weight),indices=idx,material=0,targets=[dict(POSITION=morph)],extensions={'KHR_materials_variants':dict(mappings=[dict(material=2,variants=[0])])})]),
         dict(primitives=[dict(attributes=dict(POSITION=clear,TEXCOORD_0=glassUv),indices=clearIdx,material=1)])],
 animations=[dict(name='Spline flex and hinged turn',samplers=[dict(input=time,output=turn,interpolation='LINEAR'),
                     dict(input=time,output=lift,interpolation='STEP'),dict(input=time,output=cubes,interpolation='CUBICSPLINE')],
                  channels=[dict(sampler=0,target=dict(node=3,path='rotation')),dict(sampler=1,target=dict(node=0,path='translation')),
                            dict(sampler=2,target=dict(node=1,path='weights'))])],
 extensions={'KHR_materials_variants':dict(variants=[dict(name='Unlit Magenta')])},
 extensionsUsed=['KHR_texture_transform','KHR_materials_clearcoat','KHR_materials_emissive_strength','KHR_materials_transmission','KHR_materials_ior',
                 'KHR_materials_volume','KHR_materials_anisotropy','KHR_materials_iridescence','KHR_materials_sheen','KHR_materials_unlit','KHR_materials_variants'],
 buffers=[dict(byteLength=len(binbytes))],bufferViews=views,accessors=access)
out = Path(sys.argv[1] if len(sys.argv)>1 else 'examples/assets/rig-prism.glb')
if out.suffix == '.gltf':
    source = out.with_suffix('.bin')
    doc['buffers'][0]['uri'] = source.name
    source.write_bytes(binbytes)
    out.write_text(json.dumps(doc, separators=(',',':')))
else:
    manifest=json.dumps(doc,separators=(',',':')).encode()
    manifest+=b' '*((-len(manifest))%4)
    binbytes.extend(bytes((-len(binbytes))%4))
    body=struct.pack('<I4s',len(manifest),b'JSON')+manifest+struct.pack('<I4s',len(binbytes),b'BIN\0')+binbytes
    out.write_bytes(struct.pack('<4sII',b'glTF',2,12+len(body))+body)
