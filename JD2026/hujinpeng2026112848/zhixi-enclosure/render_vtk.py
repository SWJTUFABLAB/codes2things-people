# -*- coding: utf-8 -*-
"""VTK 离屏渲染外壳预览图 (真实深度缓冲)"""
import os
import sys

import numpy as np
import vtk

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import model as M

BASE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(BASE, "build")
os.makedirs(OUT, exist_ok=True)

COL = {
    "body": (0.80, 0.83, 0.88),
    "rear_cover": (0.24, 0.27, 0.32),
    "screen_retainer": (0.12, 0.12, 0.14),
    "speaker_retainer": (0.12, 0.12, 0.14),
    "oled": (0.08, 0.32, 0.72),
    "speaker": (0.18, 0.18, 0.20),
    "breadboard": (0.08, 0.45, 0.28),
    "mic": (0.55, 0.20, 0.60),
}


def to_pd(wp, tol=0.12, ang=0.25):
    verts, tris = wp.val().tessellate(tol, ang)
    pts = vtk.vtkPoints()
    for p in verts:
        pts.InsertNextPoint(p.x, p.y, p.z)
    cells = vtk.vtkCellArray()
    for t in tris:
        cells.InsertNextCell(3)
        for i in t:
            cells.InsertCellPoint(int(i))
    pd = vtk.vtkPolyData()
    pd.SetPoints(pts)
    pd.SetPolys(cells)
    nf = vtk.vtkPolyDataNormals()
    nf.SetInputData(pd)
    nf.SetFeatureAngle(35.0)
    nf.SetConsistency(1)
    nf.SetAutoOrientNormals(1)
    nf.SplittingOn()
    nf.Update()
    return nf.GetOutput()


def make_actor(wp, name, opacity=1.0, edges=True):
    mapper = vtk.vtkPolyDataMapper()
    mapper.SetInputData(to_pd(wp))
    a = vtk.vtkActor()
    a.SetMapper(mapper)
    a.GetProperty().SetColor(*COL.get(name, (0.6, 0.6, 0.6)))
    a.GetProperty().SetOpacity(opacity)
    a.GetProperty().SetInterpolationToPhong()
    a.GetProperty().SetAmbient(0.28)
    a.GetProperty().SetDiffuse(0.78)
    a.GetProperty().SetSpecular(0.18)
    a.GetProperty().SetSpecularPower(30)
    a.GetProperty().SetBackfaceCulling(0)
    act_list = [a]
    if edges:
        fe = vtk.vtkFeatureEdges()
        fe.SetInputData(to_pd(wp))
        fe.BoundaryEdgesOn()
        fe.FeatureEdgesOn()
        fe.ManifoldEdgesOff()
        fe.NonManifoldEdgesOff()
        fe.SetFeatureAngle(35.0)
        fe.Update()
        em = vtk.vtkPolyDataMapper()
        em.SetInputConnection(fe.GetOutputPort())
        ea = vtk.vtkActor()
        ea.SetMapper(em)
        ea.GetProperty().SetColor(0.05, 0.05, 0.06)
        ea.GetProperty().SetLineWidth(0.6)
        ea.PickableOff()
        act_list.append(ea)
    return act_list


def render(actors, focal, direction, out, elev_up=(0, 0, 1), size=(1500, 1150), view_angle=24.0):
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.96, 0.965, 0.975)
    ren.TwoSidedLightingOn()
    for a in actors:
        ren.AddActor(a)
    cam = ren.GetActiveCamera()
    d = np.array(direction, dtype=float)
    d = d / np.linalg.norm(d)
    dist = 330.0
    fp = np.array(focal, dtype=float)
    cam.SetFocalPoint(*fp)
    cam.SetPosition(*(fp + d * dist))
    cam.SetViewUp(*elev_up)
    cam.SetViewAngle(view_angle)
    cam.OrthogonalizeViewUp()
    ren.ResetCameraClippingRange()

    w = vtk.vtkRenderWindow()
    w.SetOffScreenRendering(1)
    w.SetSize(*size)
    w.SetMultiSamples(8)
    w.AddRenderer(ren)
    w.Render()
    f = vtk.vtkWindowToImageFilter()
    f.SetInput(w)
    f.SetScale(1)
    f.Update()
    wr = vtk.vtkPNGWriter()
    wr.SetFileName(out)
    wr.SetInputConnection(f.GetOutputPort())
    wr.Write()
    print("wrote", out)


def dummy_parts():
    d = {}
    # 参考件按实测外框/包络建模, 用于检查间隙
    d["oled"] = M.B(
        M.OLED_CX - M.OLED_W / 2, M.OLED_CX + M.OLED_W / 2,
        M.INNER_YF, M.INNER_YF + M.OLED_T,
        M.OLED_CZ - M.OLED_H / 2, M.OLED_CZ + M.OLED_H / 2,
    )
    d["speaker"] = M.B(
        M.SPK_CX - M.SPK_W / 2, M.SPK_CX + M.SPK_W / 2,
        M.SPK_CY - M.SPK_D / 2, M.SPK_CY + M.SPK_D / 2,
        M.SPK_Z0, M.SPK_Z1,
    )
    d["breadboard"] = M.B(
        M.BB_CX - M.BB_L / 2, M.BB_CX + M.BB_L / 2,
        M.BB_FRONT_Y, M.BB_FRONT_Y + M.BB_WD,
        M.BB_Z0, M.BB_Z0 + M.BB_H,
    )
    d["mic"] = M.CZ(M.MIC_X, M.MIC_Y, M.INNER_Z1 - 1.6, M.INNER_Z1, 7.0)
    return d


def assemble(parts, dummies=None, include_cover=True, section_x=None):
    acts = []
    for n, wp in parts.items():
        if not include_cover and n == "rear_cover":
            continue
        w = wp
        if section_x is not None:
            keep = M.B(-200, section_x, -200, 200, -100, 200)
            w = wp.intersect(keep)
        acts += make_actor(w, n)
    if dummies:
        for n, wp in dummies.items():
            w = wp
            if section_x is not None:
                keep = M.B(-200, section_x, -200, 200, -100, 200)
                w = wp.intersect(keep)
            acts += make_actor(w, n, opacity=0.95, edges=False)
    return acts


if __name__ == "__main__":
    parts = M.build_all()
    d = dummy_parts()
    c = (0, 0, 31)
    render(assemble(parts), c, (0.75, -1.0, 0.55), os.path.join(OUT, "preview_iso.png"))
    render(assemble(parts), c, (0.70, 1.0, 0.50), os.path.join(OUT, "preview_back.png"))
    render(assemble(parts, d, include_cover=False), c, (0.45, 1.0, 0.42),
           os.path.join(OUT, "preview_open.png"))
    render(assemble(parts, d, section_x=0.0), c, (1.0, -0.28, 0.22),
           os.path.join(OUT, "preview_section.png"))
    render(assemble(parts), c, (0.0, -1.0, 0.0), os.path.join(OUT, "preview_front.png"))
    render(assemble(parts), c, (0.0, 0.0, 1.0), os.path.join(OUT, "preview_top.png"), elev_up=(0, -1, 0))
