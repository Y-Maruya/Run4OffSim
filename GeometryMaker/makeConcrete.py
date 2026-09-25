import pyg4ometry
import g4edgetestdata

d = g4edgetestdata.G4EdgeTestData()
reg = pyg4ometry.geant4.Registry()
r = pyg4ometry.stl.Reader(d["/eos/user/y/ymaruya/FASER/AHCAL/CAD/Run3AHCAL_UJ12_mesh.stl"], reg)
s = r.getSolid()
copper = pyg4ometry.geant4.MaterialPredefined("G4_Cu", reg)
l = pyg4ometry.geant4.LogicalVolume(s, copper, "utahteapot_lv", reg)
v = pyg4ometry.visualisation.VtkViewerColouredMaterial()
v.addLogicalVolume(l)
v.view()