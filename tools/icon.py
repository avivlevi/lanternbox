# App icon: an original little lantern-lit island built from this project's own models.
import bpy,sys,os,struct,math
A,OUT=sys.argv[sys.argv.index('--')+1:][:2]
bpy.ops.wm.read_factory_settings(use_empty=True)
mat=bpy.data.materials.new('v'); mat.use_nodes=True; nt=mat.node_tree; b=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED'); a=nt.nodes.new('ShaderNodeVertexColor'); a.layer_name='Col'; g=nt.nodes.new('ShaderNodeGamma'); g.inputs[1].default_value=2.0; nt.links.new(a.outputs[0],g.inputs[0]); nt.links.new(g.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.85
def put(n,x,y,z,s,r=0):
    d=open(os.path.join(A,n+'.mesh'),'rb').read(); c=struct.unpack_from('<I',d)[0]; v=[struct.unpack_from('<9f',d,4+36*i) for i in range(c)]
    me=bpy.data.meshes.new(n); me.from_pydata([(p[0],-p[2],p[1]) for p in v],[],[(i,i+1,i+2) for i in range(0,c,3)]); ca=me.color_attributes.new('Col','FLOAT_COLOR','CORNER')
    for i,p in enumerate(v): ca.data[i].color=(*[min(1,q) for q in p[6:9]],1)
    me.materials.append(mat); o=bpy.data.objects.new(n,me); o.location=(x,y,z); o.scale=(s,s,s); o.rotation_euler=(0,0,r); bpy.context.collection.objects.link(o)
put('stage_field',0,0,0,1.25); put('oak_1',-.62,.50,.12,.78,.6); put('tree_pine',.86,.62,.12,.80); put('streetlamp',.22,-.30,.12,1.05); put('boulder',.98,-.42,.12,.62,.8); put('bush',-1.10,-.32,.12,.78); put('mushrooms',-.42,-.82,.12,1.25); put('hedge',.42,1.02,.12,.8); put('pebbles',.25,-.95,.13,.8)
def light(k,loc,e,c,**q):
    l=bpy.data.lights.new(k,k); l.energy=e; l.color=c; o=bpy.data.objects.new(k,l); o.location=loc; bpy.context.collection.objects.link(o)
    for m,v in q.items(): setattr(l if hasattr(l,m) else o,m,v)
    return o
light('POINT',(.22,-.44,2.02),150,(1,.62,.26),shadow_soft_size=.12); s=light('SUN',(0,0,5),1.1,(.45,.58,1)); s.rotation_euler=(.6,-.5,0)
sc=bpy.context.scene; sc.world=bpy.data.worlds.new('w'); sc.world.use_nodes=True; w=next(n for n in sc.world.node_tree.nodes if n.type=='BACKGROUND'); w.inputs[0].default_value=(.035,.05,.16,1); w.inputs[1].default_value=1
c=bpy.data.cameras.new('c'); co=bpy.data.objects.new('c',c); co.location=(.05,-6.6,3.5); co.rotation_euler=(1.17,0,0); c.lens=62; bpy.context.collection.objects.link(co); sc.camera=co; c.shift_y=.03
sc.render.engine='CYCLES'; sc.cycles.samples=48; sc.cycles.use_denoising=True; sc.render.resolution_x=sc.render.resolution_y=1024; sc.view_settings.view_transform='Standard'; sc.view_settings.exposure=.35; sc.render.image_settings.color_mode='RGB'; sc.render.filepath=OUT; bpy.ops.render.render(write_still=True)
