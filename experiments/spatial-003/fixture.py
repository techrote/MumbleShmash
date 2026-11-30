"""Authored synthetic snapshots and separate scalar struct-pack byte oracle.
This producer does not import replay.py, invoke a CyberSand writer or claim
to represent valid native simulation states. No native digest is observed.
"""
import copy
import hashlib
import json
import struct
import sys
from pathlib import Path

def reference(s):
    # Separate expression of source order: no replay schema tables or helpers.
    p = struct.pack
    q, c, k = s["quantity"], s["clock"], s["config"]
    b = bytearray(b"cybersand-physical-state" + p("<IHBQQQ", 2, 1, q["mass_bits"],
                     q["baseline_water"], q["water_visible"], q["water_overfill"]))
    for name in ("kinds", "pair_rules"):
        for f in q[name]:
            b += p("<QQ", f["produced"], f["consumed"])
    b += p("<56Q", *q["pair_events"])
    for f in q["kernel_rules"]:
        b += p("<QQ", f["produced"], f["consumed"])
    b += p("<256Q", *q["material_cells"])
    b += p("<256Q", *q["prepared_material_cells"])
    seed = q["construction"]
    b += p("<B", seed is not None)
    if seed is not None:
        b += p("<BQQQQ", seed["mass_bits"], seed["baseline_water"],
               seed["normalization_produced"], seed["normalization_consumed"],
               seed["expected_final_water"])
        b += bytes.fromhex(seed["original_setup_identity"] + seed["prepared_setup_identity"] +
                           seed["original_payload_digest"] + seed["prepared_payload_digest"])
        d = seed["normalization_receipt_digest"]
        b += p("<B", d is not None)
        if d is not None:
            b += bytes.fromhex(d)
    b += p("<QQBB", c["tick_index"], c["completed_tick_index"], c["tick_failed"], c["update_epoch"])
    for r in (s["regions"]["selected"], s["regions"]["applied"]):
        b += p("<B", r is not None)
        if r is not None:
            b += p("<qqqq", *r)
    b += p("<iBIhiiiiBhBBIBBBBBB", k["chunk_size"], k["backend"],
           k["sleep_after_quiet_ticks"], k["ambient_temperature"], k["activity_block_size"],
           k["scheduling_core_size"], k["maximum_rule_radius"], k["maximum_explosion_radius"],
           k["disable_powder_exchange_targets"], k["mercury_viscosity"], k["downward_support_cells"],
           k["side_support_cells"], k["mercury_exchange_period"], k["water_version"],
           k["mass_bits"], k["coherence_ticks"], k["rest_policy"], k["transport_configured"],
           k["surface_adhesion"])
    b += bytes.fromhex(k["policy_hash"]) + p("<BQQ", 0, 0, 0)
    for key in sorted(s["chunks"], key=lambda v: tuple(map(int, v.split(",")))):
        x, y = map(int, key.split(","))
        ch = s["chunks"][key]
        for idx in sorted(ch["activity"], key=int):
            a = ch["activity"][idx]
            if a["active"] or a["next_interaction_tick"]:
                b += p("<qqQBIQ", x, y, int(idx), a["active"],
                       a["quiet_ticks"] if a["active"] else 0, a["next_interaction_tick"])
        for idx in sorted(ch["cells"], key=int):
            a = ch["cells"][idx]
            if a["material"] or a["temperature"] != k["ambient_temperature"]:
                i = int(idx)
                b += p("<qqHHBBhHhI", x*128+i%128, y*128+i//128, a["material"], a["state_a"],
                       a["state_b"], a["epoch"] if a["material"] else 0, a["temperature"],
                       0, 0, 0)
    return bytes(b)

def scalar(raw):
    h = 1469598103934665603
    for v in raw:
        h = ((h ^ v) * 1099511628211) % 18446744073709551616
    return h

def witness(s):
    raw = reference(s)
    # Both are explicitly synthetic observations; the native oracle is NOT_RUN.
    return {"raw_hex": raw.hex(), "observed_fnv": scalar(raw),
            "per_byte_oracle_fnv": scalar(raw), "raw_sha256": hashlib.sha256(raw).hexdigest()}

def cell(m=0, a=0, b=0, epoch=0, temp=200):
    return dict(material=m,state_a=a,state_b=b,epoch=epoch,temperature=temp,overfill=0,flow=0,gas=0)

def chunk(cells=None, activity=None):
    return {"cells": cells or {}, "activity": activity or {}}

def flows(n):
    return [dict(produced=i*3, consumed=i) for i in range(n)]

def initial():
    q = dict(schema_version=1,mass_bits=8,baseline_water=17,water_visible=23,
             water_overfill=0,water_ballistic=0,kinds=flows(6),pair_rules=flows(56),
             pair_events=list(range(56)),kernel_rules=flows(19),
             material_cells=[0]*256,prepared_material_cells=[0]*256,
             construction=None)
    q["material_cells"][2] = 1
    q["material_cells"][3] = 1
    q["prepared_material_cells"][2] = 2
    q["construction"] = dict(mass_bits=8,baseline_water=17,normalization_produced=6,
                             normalization_consumed=0,expected_final_water=23,
                             original_setup_identity="01"*32,prepared_setup_identity="02"*32,
                             original_payload_digest="03"*32,prepared_payload_digest="04"*32,
                             normalization_receipt_digest="05"*32)
    return dict(
        modes={k:False for k in ("pressure","wave","inertial","signed_vertical","ballistic",
               "effective_audition","external_body","external_actor","projected",
               "unknown_extension","clipped_halo")},
        quantity=q, clock=dict(tick_index=0,completed_tick_index=0,tick_failed=False,
                              update_epoch=0,in_progress=False),
        regions={"selected":[-2,-2,3,1],"applied":None},
        config=dict(chunk_size=128,backend=1,sleep_after_quiet_ticks=3,ambient_temperature=200,
                    activity_block_size=32,scheduling_core_size=64,maximum_rule_radius=2,
                    maximum_explosion_radius=64,disable_powder_exchange_targets=0,
                    mercury_viscosity=-1,downward_support_cells=8,side_support_cells=9,
                    mercury_exchange_period=30,water_version=1,mass_bits=8,
                    coherence_ticks=12,rest_policy=0,transport_configured=0,
                    surface_adhesion=0,policy_hash="42"*32,
                    policy_profile="SYNTHETIC_UNVERIFIED"),
        extent=[-1,-1,1,0],pending_explosions=[],occupied_masks=[],
        chunks={"1,0":chunk(), "0,0":chunk({"129":cell(3,23,5,2,250),"0":cell(epoch=77,temp=-9)},
               {"15":dict(active=False,quiet_ticks=99,next_interaction_tick=41),
                "0":dict(active=True,quiet_ticks=3,next_interaction_tick=0),
                "2":dict(active=False,quiet_ticks=7,next_interaction_tick=0)}),
                "-1,0":chunk({"127":cell(2,18,8,9,199)})})

def present(value):
    return {"present": True, "value":copy.deepcopy(value)}

def absent():
    return {"present":False}

def build():
    s = initial()
    trace = dict(schema="msh-cs-physical-v2-synthetic-capture-v1",evidence_kind="SYNTHETIC",
                 engine_commit="87fe0b7aa5d79bf5ed9c74c05d07816faf578bf1",
                 engine_tree="ccc9e4e6508948ca52d28d409bf61fd58b17a127",
                 scope="unprojected-v2-no-host-no-sidecars",
                 initial=dict(owner="fixture-A",generation=1,state=copy.deepcopy(s),witness=witness(s)),
                 checkpoints=[])
    seq=0
    def cp(after, changes, order, outcome="commit", owner="fixture-A", generation=1):
        nonlocal seq
        tx=len(trace["checkpoints"])+1
        events=[dict(owner=owner,generation=generation,transaction=tx,seq=seq+i,
                     path=copy.deepcopy(path),old=copy.deepcopy(old),new=copy.deepcopy(new)) for i,(path,old,new) in enumerate(changes)]
        trace["checkpoints"].append(dict(
            fence=dict(owner=owner,generation=generation,transaction=tx,begin_seq=seq,
                       end_seq=seq+len(events),completed_tick=after["clock"]["completed_tick_index"],
                       complete=True,outcome=outcome),
            events=events,independent_order=copy.deepcopy(order),after=copy.deepcopy(after),witness=witness(after)))
        seq+=len(events)
    # Full state authored independently of journal execution: negative coord,
    # cross-boundary movement, temperature-only creation, activity and clock.
    a=copy.deepcopy(s)
    moved=copy.deepcopy(a["chunks"]["-1,0"]["cells"].pop("127"))
    a["chunks"]["0,0"]["cells"]["1"]=moved
    a["chunks"]["0,-1"]=chunk({"16383":cell(epoch=88,temp=201)})
    a["clock"].update(tick_index=1,completed_tick_index=1,update_epoch=1)
    a["regions"]["applied"]=[-2,-2,3,1]
    order=[["chunks","-1,0","cells","127"],["chunks","0,0","cells","1"],
           ["chunks","0,-1"],["clock"],["regions","applied"]]
    cp(a,[(order[0],present(s["chunks"]["-1,0"]["cells"]["127"]),absent()),
          (order[1],absent(),present(moved)),
          (order[2],absent(),present(a["chunks"]["0,-1"])),
          (order[3],present(s["clock"]),present(a["clock"])),
          (order[4],present(None),present(a["regions"]["applied"]))],order)
    # Structural deletion: allocated default chunk can disappear without byte
    # change; independently captured logical state must still reconcile.
    b=copy.deepcopy(a)
    del b["chunks"]["-1,0"]
    cp(b,[(["chunks","-1,0"],present(a["chunks"]["-1,0"]),absent())],[["chunks","-1,0"]])
    # Thermal-only deletion and dormant deadline/aging update.
    c=copy.deepcopy(b)
    del c["chunks"]["0,0"]["cells"]["0"]
    c["chunks"]["0,0"]["activity"]["15"]["next_interaction_tick"]=42
    cp(c,[(["chunks","0,0","cells","0"],present(b["chunks"]["0,0"]["cells"]["0"]),absent()),
          (["chunks","0,0","activity","15","next_interaction_tick"],present(41),present(42))],
          [["chunks","0,0","cells","0"],["chunks","0,0","activity","15","next_interaction_tick"]])
    # Global-only ledger update; same tick, no cell changes.
    d=copy.deepcopy(c)
    d["quantity"]["pair_events"][7]+=1
    cp(d,[(["quantity","pair_events"],present(c["quantity"]["pair_events"]),present(d["quantity"]["pair_events"]))],
          [["quantity","pair_events"]])
    for outcome in ("refuse","abort","rollback"):
        cp(d,[],[],outcome)
    # A distinct owner cannot reuse the previous generation or tick history.
    fresh=initial()
    fresh["quantity"]["construction"]=None
    fresh["chunks"]={}
    cp(fresh,[],[],"replace","fixture-B",2)
    end=copy.deepcopy(fresh)
    end["config"]["surface_adhesion"]=1
    cp(end,[(["config","surface_adhesion"],present(0),present(1))],
          [["config","surface_adhesion"]],"commit","fixture-B",2)
    return trace

if __name__=="__main__":
    Path(sys.argv[1]).write_bytes((json.dumps(build(),sort_keys=True,separators=(",",":"))+"\n").encode("ascii"))
