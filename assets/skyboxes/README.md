Environment IBL Assets
======================

This engine expects a prefiltered specular cubemap on disk so you can swap
environments at runtime. The loader looks for a directory containing files
named like:

  prefilter_mip0_face0.hdr
  prefilter_mip0_face1.hdr
  prefilter_mip0_face2.hdr
  prefilter_mip0_face3.hdr
  prefilter_mip0_face4.hdr
  prefilter_mip0_face5.hdr
  prefilter_mip1_face0.hdr
  ...

The loader accepts .hdr first, then .png, then .jpg. All faces for a mip must
exist and be square. Face order is:
  0: +X, 1: -X, 2: +Y, 3: -Y, 4: +Z, 5: -Z

Usage:
1) Put the files in a folder, e.g. assets/skyboxes/studio/.
2) In the editor, set Background -> Skybox to that folder path.
3) Enable "Use Skybox" to load the environment IBL.

Notes:
- HDR files are loaded into an RGBA32F cubemap.
- LDR files are loaded into an RGBA8 UNORM cubemap (linear sampling).
