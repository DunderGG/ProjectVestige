# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Give the farmer's animation Blueprint the UpperBody slot the farm action montages play in
(Docs/Systems/15-EffectsAndFeedback.md, "The farm action feedback", *Animation*), headless, with the editor closed.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpFarmerUpperBodySlot.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Add --dry-run after the script path to build and check the graph without saving anything.

In ABP_Unarmed's AnimGraph, the locomotion state machine feeds the DefaultSlot node. The script puts, between them:

    locomotion -> Layered blend per bone (base pose) -> DefaultSlot
    locomotion -> Slot 'UpperBody' -> Layered blend per bone (blend pose 0, branch filter spine_01, depth 0)

so the legs keep walking while a montage in UpperBody moves the spine and everything above it. Compiling the Blueprint
registers the slot name on SK_Mannequin, which the script then saves too. Does nothing if the graph already has a
Layered blend per bone (a rerun). Every line it prints starts with "SetUpFarmerUpperBodySlot:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared

ANIM_BLUEPRINT = "/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"
SKELETON = "/Game/Characters/Mannequins/Meshes/SK_Mannequin"
SLOT_NAME = "UpperBody"
BRANCH_BONE = "spine_01"
SLOT_NODE_ACTION = "Animation|Montage|Slot'DefaultSlot'"
LAYERED_BLEND_ACTION = "Animation|Blends|Layeredblendperbone"
NODE_SPACING = 200


def log(message):
    Shared.log("SetUpFarmerUpperBodySlot", message)


def fail(message):
    Shared.fail("SetUpFarmerUpperBodySlot", message)


def find_pin(node, name):
    for pin in node.list_all_pins():
        if str(pin.get_pin_name()) == name:
            return pin
    fail("%s has no pin %s (it has %s)" % (node.get_name(), name, [str(p.get_pin_name()) for p in node.list_all_pins()]))


def connect(output_node, output_name, input_node, input_name):
    output_pin = find_pin(output_node, output_name)
    input_pin = find_pin(input_node, input_name)
    input_pin.break_pin_links()
    if not output_pin.try_create_connection(input_pin):
        fail("Can't link %s.%s to %s.%s" % (output_node.get_name(), output_name, input_node.get_name(), input_name))


def main():
    dry_run = "--dry-run" in sys.argv[1:]
    blueprint = Shared.load(ANIM_BLUEPRINT, fail)
    graph = blueprint.get_animation_graphs()[0]
    editor = unreal.BlueprintGraphEditor.get_graph_editor(graph)

    if graph.get_graph_nodes_of_class(unreal.AnimGraphNode_LayeredBoneBlend, True):
        log("the AnimGraph already has a Layered blend per bone; nothing to do")
        return
    slots = graph.get_graph_nodes_of_class(unreal.AnimGraphNode_Slot, True)
    if len(slots) != 1 or slots[0].get_editor_property("node").get_editor_property("slot_name") != "DefaultSlot":
        fail("Expected exactly one Slot node, DefaultSlot, in the AnimGraph; found %d" % len(slots))
    default_slot = slots[0]
    source_pin = find_pin(default_slot, "Source")
    linked = source_pin.list_connected_pins()
    if len(linked) != 1:
        fail("Expected the DefaultSlot's Source to be fed by one node, found %d" % len(linked))
    locomotion = linked[0].get_owning_node()
    locomotion_pose = str(linked[0].get_pin_name())
    log("locomotion is %s.%s" % (locomotion.get_name(), locomotion_pose))

    position = default_slot.get_node_pos()
    blend = editor.create_node_from_name(LAYERED_BLEND_ACTION, unreal.Vector2D(position.x - NODE_SPACING, position.y), [])
    upper_slot = editor.create_node_from_name(
        SLOT_NODE_ACTION, unreal.Vector2D(position.x - 2 * NODE_SPACING, position.y + NODE_SPACING), [])
    if not blend or not upper_slot:
        fail("Can't create the nodes (blend %s, slot %s)" % (blend, upper_slot))

    slot_struct = upper_slot.get_editor_property("node")
    slot_struct.set_editor_property("slot_name", SLOT_NAME)
    upper_slot.set_editor_property("node", slot_struct)

    blend_struct = blend.get_editor_property("node")
    filter_ = unreal.BranchFilter()
    filter_.set_editor_property("bone_name", BRANCH_BONE)
    filter_.set_editor_property("blend_depth", 0)
    layer = unreal.InputBlendPose()
    layer.set_editor_property("branch_filters", [filter_])
    blend_struct.set_editor_property("layer_setup", [layer])
    blend.set_editor_property("node", blend_struct)
    if hasattr(editor, "reconstruct_node"):
        editor.reconstruct_node(blend)

    connect(locomotion, locomotion_pose, blend, "BasePose")
    connect(locomotion, locomotion_pose, upper_slot, "Source")
    connect(upper_slot, "Pose", blend, "BlendPoses_0")
    connect(blend, "Pose", default_slot, "Source")
    log("linked locomotion -> blend (base) and -> Slot '%s' -> blend (layer 0, %s) -> DefaultSlot" % (SLOT_NAME, BRANCH_BONE))

    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    log("compiled %s" % blueprint.get_name())
    log("blend weight pin default: %s" % find_pin(blend, "BlendWeights_0").get_pin_value())
    if dry_run:
        log("dry run: nothing saved")
        return
    Shared.save(blueprint, log, fail)
    Shared.save(Shared.load(SKELETON, fail), log, fail)


main()
