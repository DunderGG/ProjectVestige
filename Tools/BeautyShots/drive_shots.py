# Copyright (C) 2026 David Bennehag and the Project Vestige contributors.
# SPDX-License-Identifier: GPL-3.0-or-later

"""The step driver the off-screen game runs for Tools/Take-BeautyShots.ps1.

Runs inside the game's Python (`-ExecCmds="py <this file>"`). A tick callback walks the shot list one step
at a time: run the shot's own console commands (a shot may set scalability, an overlay or a value), set the day and the time, optionally fill the field with the crop showcase, move the farmer to
the shot's spot, turn the view, wait for the light to settle, take `HighResShot 1` (1920x1080, no HUD),
then quit after the last shot. The farmer's own camera is the shot's camera (its spring arm stays on, so a
spot is where the farmer stands, with the camera 4 m behind). Every step logs a line that starts with
"BEAUTY:", which the PowerShell script reads back; an error ends the run early.

Settings come from environment variables the PowerShell script sets: BEAUTY_SHOTS_LIST (the shot list).
"""

import os
import sys
import time

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import shot_list  # noqa: E402

TAG = "BEAUTY:"
WORLD_PATH = "/Game/Maps/L_Farm.L_Farm"
FIRST_STEP_SECONDS = 13.0  # The map is up about 15 s into a first run in a new -userdir (guidelines section 13).
AFTER_COMMAND_SECONDS = 1.5  # After SetDay, SkipToTime and CropShowcase, before the farmer moves.
AFTER_SHOT_SECONDS = 3.0  # The screenshot is written a moment after the command.
FARMER_STANDING_HEIGHT_CM = 100.0  # Capsule half-height 96 plus a margin; the farmer settles onto the floor.
TILE_CM = 100.0
SETUP_DEADLINE_SECONDS = 90.0  # How long setup may wait for the map before the run fails.
QUIT_DELAY_SECONDS = 1.0

state = {"origin": None, "pawn": None, "controller": None, "camera": None}


def world():
    return unreal.find_object(None, WORLD_PATH)


def console(command):
    unreal.log("%s command %s" % (TAG, command))
    unreal.SystemLibrary.execute_console_command(world(), command)


def setup():
    """Returns False while the map isn't up yet, so the tick tries again (up to SETUP_DEADLINE_SECONDS)."""
    level = world()
    if level is None:
        return False
    grid = unreal.GameplayStatics.get_actor_of_class(level, unreal.FarmGrid)
    pawn = unreal.GameplayStatics.get_player_pawn(level, 0)
    controller = unreal.GameplayStatics.get_player_controller(level, 0)
    if grid is None or pawn is None or controller is None:
        return False
    state["origin"] = grid.get_actor_location()
    state["pawn"] = pawn
    state["controller"] = controller
    state["camera"] = state["pawn"].get_component_by_class(unreal.CameraComponent)
    for label, actor_class in (("well", unreal.FarmWell), ("Hob", unreal.VestigeNpcCharacter)):
        actor = unreal.GameplayStatics.get_actor_of_class(level, actor_class)
        if actor is not None:
            where = actor.get_actor_location()
            unreal.log("%s %s at %.2f, %.2f m from the field's north-west corner" % (
                TAG, label, (where.x - state["origin"].x) / 100.0, (where.y - state["origin"].y) / 100.0))
    unreal.log("%s ready, grid at %s" % (TAG, state["origin"]))
    return True


def prepare(shot):
    for command in shot["console"]:
        console(command)
    if shot["set_day"] is not None:
        console("SetDay %d" % shot["set_day"])
    if shot["skip_to_time"] is not None:
        console("SkipToTime %s" % shot["skip_to_time"])
    if shot["crop_showcase"]:
        console("CropShowcase")


def frame(shot):
    origin = state["origin"]
    spot = unreal.Vector(origin.x + shot["location"][0] * TILE_CM, origin.y + shot["location"][1] * TILE_CM,
                         origin.z + FARMER_STANDING_HEIGHT_CM)
    state["pawn"].set_actor_location(spot, False, True)
    state["pawn"].set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=shot["yaw"]), False)  # So a shown farmer faces the view.
    state["pawn"].set_actor_hidden_in_game(shot["hide_farmer"])
    state["controller"].set_control_rotation(unreal.Rotator(roll=0.0, pitch=shot["pitch"], yaw=shot["yaw"]))
    if state["camera"] is not None:
        state["camera"].set_editor_property("field_of_view", shot["fov"])
    unreal.log("%s framing %s at %s" % (TAG, shot["slug"], spot))


def take(shot):
    console("HighResShot 1")
    unreal.log("%s shot %s" % (TAG, shot["slug"]))


def build_steps(shots):
    """A list of (seconds to wait after the step before it, function)."""
    steps = [(FIRST_STEP_SECONDS, setup)]
    for shot in shots:
        steps.append((1.0, lambda s=shot: prepare(s)))
        steps.append((AFTER_COMMAND_SECONDS, lambda s=shot: frame(s)))
        steps.append((shot["settle_seconds"], lambda s=shot: take(s)))
    steps.append((AFTER_SHOT_SECONDS, lambda: console("Quit")))
    return steps


def quit_soon():
    """Ends the run after a start failure, so the game doesn't idle until the script's timeout."""
    due = time.time() + QUIT_DELAY_SECONDS

    def tick(_delta):
        if time.time() >= due:
            console("Quit")

    unreal.register_slate_post_tick_callback(tick)


def start():
    path = os.environ.get("BEAUTY_SHOTS_LIST")
    if not path:
        raise RuntimeError("BEAUTY_SHOTS_LIST is not set")
    shots = shot_list.load_shots(path)
    steps = build_steps(shots)
    progress = {"next": 0, "due": time.time() + steps[0][0], "failed": False, "retry_until": None}

    def tick(_delta):
        if progress["failed"] or progress["next"] >= len(steps) or time.time() < progress["due"]:
            return
        index = progress["next"]
        try:
            finished = steps[index][1]() is not False
            if not finished:
                if progress["retry_until"] is None:
                    progress["retry_until"] = time.time() + SETUP_DEADLINE_SECONDS
                if time.time() > progress["retry_until"]:
                    raise RuntimeError("the map was not up after %d s" % SETUP_DEADLINE_SECONDS)
                return
        except Exception as error:  # Any failure ends the run; the log line says why.
            progress["failed"] = True
            unreal.log_error("%s step %d failed: %s" % (TAG, index, error))
            console("Quit")
            return
        progress["retry_until"] = None
        progress["next"] += 1
        if progress["next"] < len(steps):
            progress["due"] = time.time() + steps[progress["next"]][0]

    unreal.register_slate_post_tick_callback(tick)
    unreal.log("%s %d shots queued" % (TAG, len(shots)))


try:
    start()
except Exception as error:
    unreal.log_error("%s could not start: %s" % (TAG, error))
    quit_soon()
