#!/usr/bin/env python3
"""Compare all inherited views 0–56 against v0.3.2, using unit gain."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT.parent / "Luminal-Ray-AO-v0.3.2"
prefix = (ROOT / "tests/run_validation.py").read_text().split("with tempfile.TemporaryDirectory() as tmp:")[0]
prefix = prefix.replace("ROOT=Path(__file__).resolve().parents[1]", "ROOT=Path(INPUT_PATH)")
adapter = (ROOT / "tests/fixture.cpp").read_text().split("int main(){", 1)[0]
driver = r'''
#include "fixture_adapter.hpp"
static void emit(float4 value){
    std::cout<<value.x<<','<<value.y<<','<<value.z<<','<<value.w<<';';
}
int main(){
    std::mt19937 rng(27026);
    std::uniform_real_distribution<float> u(0,1);
    const Scene scenarios[]={FLAT,DARK_BLOCKER,BRIGHT_BLOCKER,SLOPE,TEXTURE_ONLY,INVALID,BLACK_FLAT,WEST_BLOCKER,
        LOW_DEPTH,THIN_BLOCKER,LOW_FLAT,LOW_SLOPE,BLACK_RAY,WHITE_RAY,ANGULAR_FIELD,ANGULAR_MISSING,OPPOSED_BLOCKERS,
        EDGE_FIELD,EDGE_RASTER,CORNER_MISSING,NARROW_SLIT,CONCORDANCE_PROFILE};
    std::cout<<std::hexfloat;
    for(int trial=0;trial<600;trial++){
        Scene sample=scenarios[trial%(sizeof(scenarios)/sizeof(scenarios[0]))];
        LuminalRayAO_Reach=4+28*u(rng);
        LuminalRayAO_CueRadius=2+10*u(rng);
        LuminalRayAO_OverallStrength=trial%7==0?0:u(rng);
        LuminalRayAO_Enabled=trial%11!=0;
        LuminalRayAO_SceneAware=trial%2==0;
        LuminalRayAO_ConcordanceEnabled=trial%3!=0;
        LuminalRayAO_ConcordanceApplicationGain=trial%4;
        geometryHeading=unitAngle(u(rng)*360);
        luminalHeading=unitAngle(u(rng)*360);
        fixturePixel=trial%2?float2(.01f,.01f):float2(.008f,.012f);
        edgePhase=u(rng)*LuminalRayAO_CueRadius;
        edgeWidth=trial%2?3.f:0.f;
        rasterShift={u(rng),u(rng)};
        profileFar=u(rng);
        float2 uv=trial%3?float2(.5f,.5f):float2(u(rng),u(rng));
        for(int view=0;view<57;view++){
            LuminalRayAO_WeightViewGain=view==30?1.f:(trial%2?128.f:512.f);
            auto output=run(sample,view,uv);
            emit(output);emit(cachedEvidence);emit(cachedDirection);emit(cachedSceneReference);
            std::cout<<depthReads<<','<<colorReads<<','<<sceneReads<<','<<sceneLookupReads<<','<<observations.size()<<';';
            for(auto o:observations)std::cout<<o.light<<','<<o.weight<<','<<o.distance<<','<<o.block<<';';
            std::cout<<'\n';
        }
    }
}
'''
def run(candidate):
    local_prefix=(candidate / "tests/run_validation.py").read_text().split("with tempfile.TemporaryDirectory() as tmp:")[0]
    local_prefix=local_prefix.replace("ROOT=Path(__file__).resolve().parents[1]", "ROOT=Path(INPUT_PATH)")
    local_adapter=(candidate / "tests/fixture.cpp").read_text().split("int main(){", 1)[0]
    context = {"INPUT_PATH": str(candidate)}
    exec(compile(local_prefix, str(candidate / "tests/run_validation.py"), "exec"), context)
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)
        body=context["body"]
        if "float4 LuminalRayAO_SceneReferencePS(" not in body:
            # Baseline had no reference pass; explicitly model no separate reads/payload.
            body += "\nstatic float4 LuminalRayAO_SceneReferencePS(float4, float2){return float4(0,0,0,0);}\n"
        (path / "extracted.hpp").write_text(body)
        (path / "fixture_adapter.hpp").write_text(local_adapter)
        (path / "driver.cpp").write_text(driver)
        exe = path / "driver"
        subprocess.run(["g++", "-std=c++17", "-fsingle-precision-constant", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-Wno-unused-parameter", "-Wno-unused-function", "-I", str(path), "-I", str(context["MODULE"] / "api"),
                        str(path / "driver.cpp"), "-o", str(exe)], check=True)
        return subprocess.check_output([str(exe)]), hashlib.sha256(context["EFFECT"].read_bytes()).hexdigest()

old, old_sha = run(BASE)
new, new_sha = run(ROOT)
assert len(new.splitlines()) == 34200
assert new == old, "inherited output, evidence, read counts, or admitted stream changed"
record = {"status": "PASS_BIT_IDENTICAL_HOST_RECORDS", "baseline_sha256": old_sha, "candidate_sha256": new_sha,
          "cases": 34200, "views": list(range(57)), "scenes": 22, "scene_aware": "alternating on/off", "view_30_gain": 1, "other_views_gain": [128,512],
          "compared": ["display RGBA", "evidence RGBA", "direction RGBA", "depth/color read counts", "admitted sample stream"],
          "old_record_sha256": hashlib.sha256(old).hexdigest(), "new_record_sha256": hashlib.sha256(new).hexdigest(),
          "native_gpu_equivalence": "NOT_ESTABLISHED"}
(ROOT / "evidence/PRESERVATION.json").write_text(json.dumps(record, indent=2) + "\n")
print(json.dumps(record, indent=2))
