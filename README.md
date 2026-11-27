# Car Demo (Unreal Engine 5.7)

A work-in-progress Android prototype: a flat collidable ground, a car model, touch controls and a simple raycast-suspension car pawn. This is a prototype, not a tested realistic vehicle simulation. Unreal and Android builds may fail until the toolchain and imported model are verified.

`Assets/CarConcept/CarConcept.glb` is the original model. The FBX was generated from it with Blender; credits and license are in that folder. `Tools/create_content.py` imports the FBX and creates a basic map inside Unreal Editor. GitHub Actions attempts to build it; engine files and secrets are not committed.
