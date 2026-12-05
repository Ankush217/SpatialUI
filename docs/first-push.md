# Push SpatialUI to a new GitHub repository

The source archive has no `.git` directory or remote. Create and review
the initial commit locally before pushing. You can build and run the project
without a GitHub account.

## 1. Authenticate and commit locally

Extract the archive and open a shell in `SpatialUI/`. If `gh auth status`
already shows the GitHub account you want, skip the login command.

```bash
gh auth status
gh auth login --hostname github.com --git-protocol https
gh auth setup-git
git init -b main
git add -- .
git status --short
git diff --cached --stat
git commit -m "Initial SpatialUI 0.9.2 developer preview"
```

Review what is staged before committing. Expect the README, licenses, headers,
sources, shaders, fonts, examples, and tests. Do not stage build directories,
executables, local config, or credentials. If Git reports that author identity
is missing, run `git config user.name "YOUR NAME"` and
`git config user.email "YOUR EMAIL"` inside the repository, then retry the
commit. You can use the noreply address shown in your GitHub email settings.

## 2. Create the private repo and push

```bash
gh repo create SpatialUI --private --source=. --remote=origin --push
gh repo view --web
```

This creates a **new private** repository under your active GitHub account,
sets `origin`, and pushes your commit. Change the name if it already exists.
Use `--public` instead of `--private` only if you intend to publish the
source and are authorized to license it. Do not pre-initialize the GitHub
repository with a README or license; those files already exist locally.

If you created the empty repository on GitHub already, use its HTTPS URL
instead of creating it again:

```bash
git remote add origin https://github.com/YOUR-USERNAME/SpatialUI.git
git push -u origin main
```

If `origin` already exists, inspect `git remote -v` before doing anything
else. Don't force-push or replace an unrelated remote. Confirm the resulting
URL and branch with `git remote -v` and `git status -sb`.

Reference: [GitHub CLI repo create manual](https://cli.github.com/manual/gh_repo_create).
