# 12. Camera

One of the [system guides](../Systems.md); read [How to use this document](../Systems.md#how-to-use-this-document) first.

**Status:** native spring arm and follow camera on `AVestigePlayerCharacter`.

**References:** Epic's "Cameras" and "Camera Shakes" pages; Lyra's `ULyraCameraComponent` with a stack of `ULyraCameraMode` objects that blend (third person, aiming, death).

**Rules:**

- Create `CameraBoom` and `FollowCamera` as default subobjects. Keep their names stable so Blueprint overrides survive. Attach the 400 cm arm to the root and let it follow pawn control rotation. Attach the camera to `USpringArmComponent::SocketName` and leave control rotation off on the camera. The arm handles obstructions.
- Keep the spring arm camera until a second camera behavior is needed (a dialogue close-up, an interior, a building mode). Then adopt Lyra's idea: camera modes as small classes on a stack, blended by the camera component, chosen by whoever needs them (dialogue pushes a dialogue mode).
- The camera only presents; it never changes game state. Aiming by looking reads the controller's yaw ([section 5](05-Input.md)), never the camera's transform.
- The follow camera's post-process settings carry no look values. The one thing on them is the focus outline's blendable, which `UVestigeFocusMarkerComponent` adds while something is marked ([section 15](15-EffectsAndFeedback.md)).

**Pitfalls:**

- Several systems setting the camera's transform directly. Everything goes through one camera owner.
