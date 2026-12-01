# Enclosure CAD checkpoint

Original filenames retained to avoid unnecessarily breaking SolidWorks references. Copied from the user's saved files on December 1, 2026.

| File | Intended role |
| --- | --- |
| LED Assem1.SLDASM | Main enclosure assembly |
| LED Matrix.SLDASM | Imported PCB assembly |
| LED Matrix.step | PCB STEP export, copied from the KiCad project folder |
| Part1.SLDPRT / Part1.STL | Front frame/enclosure |
| Backplate.SLDPRT / Backplate.STL | Backplate with PCB mounting posts |
| Part2.SLDPRT / Part2.STL | Removable cable clamp bar |

The part mapping follows the design conversation and saved filenames; native CAD was not rebuilt in this upload. The STEP file is included as a reference, not as a replacement for the assembly's embedded/imported components.

## Design record
- LED matrix: 240 x 120 mm; nominal enclosure front border 10 mm.
- Frame/backplate corner-hole pattern: user-confirmed 242 x 122 mm center spacing.
- PCB: 84 x 57.5 mm; mounting-hole pattern 76.5 x 50 mm; planned posts 20 mm tall.
- Features include two USB-C access openings, cable exit, internal two-screw clamp, and wall-mount keyholes.
- M3 PCB/clamp fasteners; M4 wall-mount keyholes. Actual wall screws determine the keyhole entry diameter.
- Friend handling printing material/process. No physical-fit or strength validation is claimed.

## Before printing or sharing CAD
The backplate STL was saved at 13:30 on November 17, while its native part was saved at 13:50. This does not prove geometry changed, but regenerate that STL from the latest native part before treating it as final.

These files are a saved-file checkpoint, not a SolidWorks Pack and Go package. Assembly dependency resolution has not been verified on another computer. If SolidWorks requests missing references, resolve the local parts and PCB import, then use Pack and Go for a portable package.

Earlier screenshots showed five solid bodies in the frame. Confirm the intended frame/post joins and connected printable solids in the native CAD or slicer; a screenshot alone did not establish that this was corrected.
