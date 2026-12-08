"""Publish only the artifacts of this manually requested, release-tagged Actions run."""
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from build import VERSION


def main(folder):
    repo=os.environ["GITHUB_REPOSITORY"]
    reuse=os.environ.get("WP_TEST_RUN","")
    run=reuse or os.environ["GITHUB_RUN_ID"]
    base="repos/"+repo
    ref=os.environ["GITHUB_REF"]
    if (os.environ["GITHUB_EVENT_NAME"]!="workflow_dispatch" or not run.isdecimal() or
            ref!=("refs/heads/main" if reuse else "refs/tags/v"+VERSION)):
        raise RuntimeError("Publication requires a manually selected matching release tag")
    def api(path,method="GET",data=None):
        opts=["gh","api","--method",method,base+path]
        if data is not None:opts+=["--input","-"]
        return json.loads(subprocess.check_output(opts,input=None if data is None else json.dumps(data).encode()))

    sha=api("/commits/v"+VERSION)["sha"]
    tested=api("/actions/runs/"+run)
    if (tested["head_sha"]!=sha or tested["head_repository"]["full_name"]!=repo or
            tested["path"].split("@")[0]!=".github/workflows/macos.yml" or tested["event"]!="workflow_dispatch" or
            (not reuse and os.environ["GITHUB_SHA"]!=sha) or api("/releases/tags/v"+VERSION)["draft"]):
        raise RuntimeError("Windows release tag is not the selected published commit")
    jobs=api(f"/actions/runs/{run}/jobs")["jobs"]
    intel,=[j for j in jobs if j["name"]=="Build universal bundles and run on Intel"]
    arm,=[j for j in jobs if j["name"]=="Run the identical archives on Apple silicon"]
    if intel["conclusion"]!="success":raise RuntimeError("Intel rendering did not pass")
    preview=arm["conclusion"]!="success"
    if preview:
        check=arm["check_run_url"].rsplit("/",1)[1]
        if not check.isdecimal():raise RuntimeError("Invalid check run")
        notes=api("/check-runs/"+check+"/annotations")
        if arm["conclusion"]!="cancelled" or arm["runner_name"] or arm["steps"] or not any("not acquired" in a["message"] for a in notes):
            raise RuntimeError("Apple silicon tests failed or were interrupted; not publishing")

    names={f"WinterPostcards-macOS-universal-{kind}.zip" for kind in ("player","screensaver")}
    sums={}
    for line in (folder/"SHA256SUMS").read_text().splitlines():
        h,name=line.split()
        if name not in names or name in sums or not re.fullmatch("[0-9a-f]{64}",h):raise ValueError("Invalid archive manifest")
        with (folder/name).open("rb") as f:
            if hashlib.file_digest(f,"sha256").hexdigest()!=h:raise ValueError(name)
        sums[name]=h
    if set(sums)!=names:raise ValueError("Missing Mac archive")
    tag="macos-v"+VERSION+"-1"
    body=(f"Universal Winter Postcards {VERSION} for Apple silicon and Intel. Requires macOS 13 or later with Metal.\n\n"
          "Extract **Winter Postcards.app** from the player ZIP or **Winter Postcards.saver** from the screensaver ZIP. "
          "Choose the app for live manual control, or double-click the saver to install it in Screen Saver settings. "
          "Neither bundle needs the Windows EXE, Wine, internet access or external art files.\n\n"
          "**Signing:** ad-hoc signed, not Developer ID signed or notarized. Gatekeeper or a managed Mac can block these downloads. "
          f"[Installation and build notes](https://github.com/{repo}/blob/{tag}/macos/README.md).\n\n"
          +("**Validation:** live Intel app, screensaver and all 23 rendering paths passed. Both architecture slices and signatures were checked. "
            "Apple silicon runtime testing is pending: GitHub did not allocate its requested ARM runner. This is a preview release.\n\n"
            if preview else "**Validation:** the same zipped player and screensaver passed native Metal rendering tests on both Intel and Apple silicon.\n\n")
          +f"[Verification run](https://github.com/{repo}/actions/runs/{run}). SHA-256:\n```\n"
          +"".join(f"{h}  {n}\n" for n,h in sorted(sums.items()))+"```")
    matches=[r for r in api("/releases?per_page=100") if r["tag_name"]==tag]
    if matches:
        release,=matches
        if not release["draft"] or release["target_commitish"]!=sha:raise RuntimeError("Refusing to overwrite an existing Mac release")
    else:
        release=api("/releases","POST",{"tag_name":tag,"target_commitish":sha,"name":f"Winter Postcards {VERSION} for Mac",
                                        "body":body,"draft":True,"prerelease":preview})
    def valid(asset):
        n=asset["name"]
        return n in names and asset["state"]=="uploaded" and asset["size"]==(folder/n).stat().st_size and asset.get("digest")=="sha256:"+sums[n]
    if any(not valid(a) for a in release["assets"]):raise RuntimeError("Draft contains an unexpected asset")
    for name in sorted(names-{a["name"] for a in release["assets"]}):
        subprocess.run(["gh","release","upload",tag,str(folder/name),"--repo",repo],check=True)
    endpoint="/releases/"+str(release["id"])
    assets=api(endpoint)["assets"]
    if len(assets)!=2 or not all(map(valid,assets)):raise RuntimeError("GitHub did not verify both asset digests")
    published=api(endpoint,"PATCH",{"draft":False,"prerelease":preview,"make_latest":"false","body":body})
    if published["draft"] or not published["published_at"]:raise RuntimeError("Mac release is not public")
    print(published["html_url"])


if __name__=="__main__":
    main(Path(sys.argv[1]))
