# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later WITH AdditionRef-Vestige-Unreal-Exception

r"""Set up the seed shop content (Docs/Systems/26-Shops.md), headless, with the editor closed and VestigeEditor built.

From the project folder in Command Prompt (cmd.exe), with UnrealEditor-Cmd.exe on PATH:

    UnrealEditor-Cmd.exe "%CD:\=/%/Vestige.uproject" -run=pythonscript ^
        -script="%CD:\=/%/EditorScripts/SetUpSeedShop.py" ^
        -EnablePlugins=PythonScriptPlugin -unattended -nopause -nullrhi -nosplash

Needs the two cabinet meshes: run ImportProp.py for SM_ShopDispenser_SureSprout and SM_ShopDispenser_Hearthwell first.

1. DA_Shop_Farm (the seeds) and DA_Shop_FarmMachines (the machines) in /Game/Vestige/Shops: makes a missing one and sets its
   ContentId, display name and offers, in order and at the prices below. Keeps offers it doesn't know, after its own, but takes
   out an item that another of these shops sells.
2. DA_FeedbackResponses: adds missing shop responses and updates the original seed-only refusal to cover all offers.
   The update keeps the text key and the response's sound.
3. The step keys (Docs/Systems/05-Input.md): makes IA_StepNext and IA_StepPrevious, maps their keys in IMC_Farming and adds
   their entries to DA_InputConfig_Player.
4. BP_ShopDispenser_Seeds and BP_ShopDispenser_Machines (/Game/Vestige/Blueprints, parent AFarmShopDispenser): makes a missing
   one and sets its ShopId and its brand's mesh.
5. L_Farm: ends with exactly one of each at X 1880, Y 900 and 1000, Z 0, yaw 180. Removes every other dispenser, places a
   missing one and puts back one that was moved.

It changes and saves those assets and the map, and nothing else. Run it again at any time: it only writes what differs.
Every line it prints starts with "SetUpSeedShop:".
"""

import os
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))  # the project folder, for the EditorScripts package
from EditorScripts import Shared  # noqa: E402

SHOP_FOLDER = "/Game/Vestige/Shops"
# Each shop: asset name, ContentId, display name and offers. The prices are the game designer's (Docs/GameDesign.md, section 6 and
# section 9, Economy). The order is the one a dispenser steps through, so the first offer is the one it starts on.
SEED_SHOP_ID = "Base.FarmShop"
MACHINE_SHOP_ID = "Base.FarmMachineShop"
SHOPS = [
    ("DA_Shop_Farm", SEED_SHOP_ID, "Farm Shop", [
        ("Base.TurnipSeeds", 10),
        ("Base.PotatoSeeds", 20),
        ("Base.CabbageSeeds", 40),
        ("Base.CleanupCropSeeds", 15),
    ]),
    ("DA_Shop_FarmMachines", MACHINE_SHOP_ID, "Farm Machine Shop", [
        ("Base.Sprinkler", 500),
    ]),
]

FEEDBACK_RESPONSES = "/Game/Vestige/UI/DA_FeedbackResponses"
TEXT_NAMESPACE = "VestigeFeedback"
REFUSAL_TAG = "Vestige.Feedback.Shop.NotEnoughMoney"
LEGACY_REFUSAL = "Not enough coins. These seeds cost {Price}."
# The texts are the ones in Docs/Systems/26-Shops.md's feedback table; keep them in step.
FEEDBACK_ROWS = {
    "Vestige.Feedback.Shop.Bought": "Bought: {Item} ×{Count} for {Price}.",
    REFUSAL_TAG: "Not enough coins. This costs {Price}.",
}

INPUT_FOLDER = "/Game/Vestige/Input/"
STEP_CONTEXT = INPUT_FOLDER + "IMC_Farming"
INPUT_CONFIG = INPUT_FOLDER + "DA_InputConfig_Player"
# Each step action: asset name, input tag (also its mapping name), player-facing name, and its keyboard and gamepad key.
STEP_ACTIONS = [
    ("IA_StepNext", "Vestige.Input.StepNext", "Next offer", ["R", "Gamepad_DPad_Right"]),
    ("IA_StepPrevious", "Vestige.Input.StepPrevious", "Previous offer", ["Q", "Gamepad_DPad_Left"]),
]

BLUEPRINT_FOLDER = "/Game/Vestige/Blueprints"
MESH_FOLDER = "/Game/Vestige/Meshes/"
# Each dispenser: its Blueprint, the shop it sells, its cabinet's mesh and its place in L_Farm.
DISPENSERS = [
    ("BP_ShopDispenser_Seeds", SEED_SHOP_ID, "SM_ShopDispenser_SureSprout", unreal.Vector(1880.0, 900.0, 0.0)),
    ("BP_ShopDispenser_Machines", MACHINE_SHOP_ID, "SM_ShopDispenser_Hearthwell", unreal.Vector(1880.0, 1000.0, 0.0)),
]

MAP_PATH = "/Game/Maps/L_Farm"
YAW = 180.0
# How far a placed cabinet may be from its place, in cm and degrees, before it is put back.
PLACE_TOLERANCE = 0.1


def log(message):
    Shared.log("SetUpSeedShop", message)


def fail(message):
    Shared.fail("SetUpSeedShop", message)


def load(path):
    return Shared.load(path, fail)


def save(asset):
    Shared.save(asset, log, fail)


def make_tag(name):
    return Shared.make_tag(name, unreal.GameplayTagLibrary.is_gameplay_tag_valid, fail)


def text_literal(namespace, key, source):
    for value in (namespace, key, source):
        if '"' in value or "\\" in value:
            fail("A text for import_text holds a quote or a backslash: " + value)
    return 'NSLOCTEXT("{0}", "{1}", "{2}")'.format(namespace, key, source)


def make_id(asset_type, name):
    return unreal.PrimaryAssetId(unreal.PrimaryAssetType(asset_type), name)


def id_text(asset_id):
    return "{0}:{1}".format(asset_id.get_editor_property("primary_asset_type").get_editor_property("name"),
                            asset_id.get_editor_property("primary_asset_name"))


def offers_text(offers):
    return ", ".join("{0} {1}".format(id_text(offer.get_editor_property("item_id")), offer.get_editor_property("price"))
                     for offer in offers)


def set_up_shop(name, content_id, display_name, stated_offers):
    path = SHOP_FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        shop = load(path)
        log(path + " exists")
    else:
        factory = unreal.DataAssetFactory()
        factory.set_editor_property("data_asset_class", unreal.VestigeShopData)
        shop = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, SHOP_FOLDER, unreal.VestigeShopData, factory)
        if shop is None:
            fail("Can't create " + path)
        log("created " + path)

    changed = False
    for property_name, value in (("content_id", content_id), ("display_name", display_name)):
        if str(shop.get_editor_property(property_name)) != value:
            shop.modify()
            shop.set_editor_property(property_name, value)
            log("set {0} {1} to {2}".format(name, property_name, value))
            changed = True

    old_offers = list(shop.get_editor_property("offers"))
    offers = []
    for item_name, price in stated_offers:
        offer = unreal.VestigeShopOffer()
        offer.set_editor_property("item_id", make_id("VestigeItem", item_name))
        offer.set_editor_property("price", price)
        offers.append(offer)
    # This shop's own items are stated above, and an item of another shop here belongs to that shop alone.
    stated_ids = {id_text(make_id("VestigeItem", item_name)) for _, _, _, shop_offers in SHOPS for item_name, _ in shop_offers}
    offers += [offer for offer in old_offers if id_text(offer.get_editor_property("item_id")) not in stated_ids]
    if offers_text(offers) != offers_text(old_offers):
        shop.modify()
        shop.set_editor_property("offers", offers)
        log("set the offers of {0} to {1} (they were: {2})".format(name, offers_text(offers), offers_text(old_offers) or "none"))
        changed = True

    if changed:
        save(shop)
    else:
        log(name + " already has its ID, name and offers")


def add_feedback_rows():
    asset = load(FEEDBACK_RESPONSES)
    responses = asset.get_editor_property("responses")
    by_name = {str(unreal.GameplayTagLibrary.get_tag_name(tag)): tag for tag in responses.keys()}
    changed = False

    for tag_name, text in sorted(FEEDBACK_ROWS.items()):
        key = tag_name[len("Vestige.Feedback."):]
        if tag_name in by_name:
            tag = by_name[tag_name]
            old_response = responses[tag]
            old_message = str(old_response.get_editor_property("message"))
            if tag_name == REFUSAL_TAG and old_message == LEGACY_REFUSAL:
                # Import the whole row so its localized text identity and existing audio settings survive.
                exported = old_response.export_text()
                old_source = '"' + LEGACY_REFUSAL + '"'
                if exported.count(old_source) != 1:
                    fail("Cannot migrate the original shop refusal with its localization key intact: " + exported)
                response = unreal.VestigeFeedbackResponse()
                response.import_text(exported.replace(old_source, '"' + text + '"', 1))
                responses[tag] = response
                log("updated " + tag_name + " for seed and sprinkler offers")
                changed = True
            elif old_message != text:
                unreal.log_warning("SetUpSeedShop: kept the row " + tag_name + " as it is; its text differs from the designer's")
            continue
        response = unreal.VestigeFeedbackResponse()
        response.import_text("(Message={0})".format(text_literal(TEXT_NAMESPACE, key, text)))
        responses[make_tag(tag_name)] = response
        log("added the row " + tag_name)
        changed = True

    if not changed:
        log("DA_FeedbackResponses already has the shop rows")
        return
    asset.modify()
    asset.set_editor_property("responses", responses)
    save(asset)


def has_mapping(context, action, key_name):
    for mapping in context.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        key = mapping.get_editor_property("key").get_editor_property("key_name")
        if mapping.get_editor_property("action") == action and str(key) == key_name:
            return True
    return False


def config_entries(config):
    """The input config's entries as {tag name: action}."""
    return {str(unreal.GameplayTagLibrary.get_tag_name(entry.get_editor_property("input_tag"))): entry.get_editor_property("input_action")
            for entry in config.get_editor_property("native_input_actions")}


def set_up_step_input():
    def log_parts(*parts):
        log(" ".join(str(part) for part in parts))

    context = load(STEP_CONTEXT)
    config = load(INPUT_CONFIG)
    actions = {}
    context_changed = False
    for name, tag_name, display_name, key_names in STEP_ACTIONS:
        action = Shared.make_input_action(name, INPUT_FOLDER, tag_name, display_name, display_name, log_parts, save)
        actions[tag_name] = action
        context_changed = Shared.map_input_keys(context, action, key_names, has_mapping, Shared.make_key, log_parts) or context_changed
    if context_changed:
        save(context)

    known = config_entries(config)
    entries = list(config.get_editor_property("native_input_actions"))
    missing = [tag_name for tag_name in actions if tag_name not in known]
    for tag_name in missing:
        make_tag(tag_name)  # fails when the C++ that defines the tag isn't built
        # The entry's fields are EditDefaultsOnly, which Python refuses to set on a struct of its own; importing the whole struct works.
        entry = unreal.VestigeInputAction()
        entry.import_text('(InputAction="{0}",InputTag=(TagName="{1}"))'.format(actions[tag_name].get_path_name(), tag_name))
        entries.append(entry)
    if missing:
        config.modify()
        config.set_editor_property("native_input_actions", entries)
        log("added {0} to {1}".format(", ".join(missing), INPUT_CONFIG))
    known = config_entries(config)
    for tag_name, action in actions.items():
        if known.get(tag_name) != action:
            fail("{0} names {1} for {2}, not {3}".format(INPUT_CONFIG, known.get(tag_name), tag_name, action.get_path_name()))
    if missing:
        save(config)


def find_or_create_blueprint(name):
    path = BLUEPRINT_FOLDER + "/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        log(path + " exists")
        return load(path)
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", unreal.FarmShopDispenser)
    blueprint = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, BLUEPRINT_FOLDER, unreal.Blueprint, factory)
    if blueprint is None:
        fail("Can't create " + path)
    log("created " + path)
    return blueprint


def set_property(target, name, value, label):
    if target.get_editor_property(name) == value:
        return False
    target.modify()
    target.set_editor_property(name, value)
    log("set {0} {1} to {2}".format(label, name, value))
    return True


def set_up_id(blueprint, label, property_name, asset_id):
    dispenser = unreal.get_default_object(blueprint.generated_class())
    if id_text(dispenser.get_editor_property(property_name)) == id_text(asset_id):
        return False
    dispenser.modify()
    dispenser.set_editor_property(property_name, asset_id)
    log("set {0} {1} to {2}".format(label, property_name, id_text(asset_id)))
    return True


def compile_and_save(blueprint):
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    save(blueprint)


def set_up_blueprints():
    """Returns each dispenser's Blueprint by its name."""
    meshes = {mesh_name: load(MESH_FOLDER + mesh_name) for _, _, mesh_name, _ in DISPENSERS}
    blueprints = {}
    for name, shop_id, mesh_name, _ in DISPENSERS:
        blueprint = find_or_create_blueprint(name)
        component = unreal.get_default_object(blueprint.generated_class()).get_editor_property("dispenser_mesh")
        if component is None:
            fail(name + "'s class has no DispenserMesh component")
        changed = set_up_id(blueprint, name, "shop_id", make_id("VestigeShop", shop_id))
        changed = set_property(component, "static_mesh", meshes[mesh_name], name) or changed
        if changed:
            compile_and_save(blueprint)
        blueprints[name] = blueprint
    return blueprints


def is_in_place(actor, location):
    offset = actor.get_actor_location() - location
    turn = (actor.get_actor_rotation().yaw - YAW + 180.0) % 360.0 - 180.0
    return offset.length() <= PLACE_TOLERANCE and abs(turn) <= PLACE_TOLERANCE


def place_dispensers(blueprints):
    if not unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH):
        fail("Can't load " + MAP_PATH)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    placed = [actor for actor in actors.get_all_level_actors() if isinstance(actor, unreal.FarmShopDispenser)]
    rotation = unreal.Rotator(0.0, 0.0, YAW)
    changed = False
    for name, _, _, location in DISPENSERS:
        dispenser_class = blueprints[name].generated_class()
        kept = next((actor for actor in placed if actor.get_class() == dispenser_class), None)
        if kept is None:
            kept = actors.spawn_actor_from_class(dispenser_class, location, rotation)
            if kept is None:
                fail("Can't spawn " + name)
            kept.set_actor_label(name)
            log("placed {0} at {1}".format(name, location))
            changed = True
        else:
            placed.remove(kept)
            if not is_in_place(kept, location):
                log("moved {0} from {1} back to {2}".format(name, kept.get_actor_location(), location))
                kept.modify()
                kept.set_actor_location_and_rotation(location, rotation, False, False)
                changed = True

    # What is left is of another class, or a second one of these.
    for actor in placed:
        log("removed {0} ({1})".format(actor.get_actor_label(), actor.get_class().get_name()))
        if not actors.destroy_actor(actor):
            fail("Can't remove a dispenser from " + MAP_PATH)
        changed = True
    if not changed:
        log("L_Farm already has its two dispensers in place")
        return
    if not unreal.EditorLoadingAndSavingUtils.save_current_level():
        fail("Can't save " + MAP_PATH)
    log("saved " + MAP_PATH)


def print_facts(blueprints):
    for name, _, _, _ in SHOPS:
        shop = load(SHOP_FOLDER + "/" + name)
        log("fact: {0} content_id = {1}, display_name = {2}, offers = {3}".format(
            name, shop.get_editor_property("content_id"), shop.get_editor_property("display_name"),
            offers_text(shop.get_editor_property("offers"))))
    responses = load(FEEDBACK_RESPONSES).get_editor_property("responses")
    for tag, response in responses.items():
        name = str(unreal.GameplayTagLibrary.get_tag_name(tag))
        if name in FEEDBACK_ROWS:
            log("fact: DA_FeedbackResponses {0} = {1}".format(name, response.export_text()))
    for tag_name, action in config_entries(load(INPUT_CONFIG)).items():
        log("fact: DA_InputConfig_Player {0} = {1}".format(tag_name, action.get_path_name() if action else "None"))
    for mapping in load(STEP_CONTEXT).get_editor_property("default_key_mappings").get_editor_property("mappings"):
        action = mapping.get_editor_property("action")
        log("fact: IMC_Farming {0} = {1}".format(
            mapping.get_editor_property("key").get_editor_property("key_name"), action.get_name() if action else "None"))
    for name, blueprint in blueprints.items():
        dispenser = unreal.get_default_object(blueprint.generated_class())
        component = dispenser.get_editor_property("dispenser_mesh")
        mesh = component.get_editor_property("static_mesh")
        log("fact: {0} shop_id = {1}, mesh = {2}, scale = {3}, location = {4}".format(
            name, id_text(dispenser.get_editor_property("shop_id")), mesh.get_path_name() if mesh else "None",
            component.get_editor_property("relative_scale3d"), component.get_editor_property("relative_location")))
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    for actor in actors.get_all_level_actors():
        if isinstance(actor, unreal.FarmShopDispenser):
            log("fact: L_Farm dispenser {0} ({1}) at {2}, yaw {3}".format(
                actor.get_actor_label(), actor.get_class().get_name(), actor.get_actor_location(),
                actor.get_actor_rotation().yaw))


def main():
    for name, content_id, display_name, offers in SHOPS:
        set_up_shop(name, content_id, display_name, offers)
    add_feedback_rows()
    set_up_step_input()
    blueprints = set_up_blueprints()
    place_dispensers(blueprints)
    print_facts(blueprints)
    log("done")


if __name__ == "__main__":
    main()
