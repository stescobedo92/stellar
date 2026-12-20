# Stellar documentation

[Español](https://stescobedo92.github.io/stellar/) · [English](https://stescobedo92.github.io/stellar/en/)

The VitePress source root is `docs/site`. Spanish lives at the root and English
under `en/`. Use matching file names so the language menu keeps the current
topic. Shared C++ programs live in `site/public/examples/`. Only files under
`site/public/` should be treated as public downloads.

## Local preview

Use Node.js 24 and npm. From the repository root run the following commands.

```sh
cd docs
npm ci --ignore-scripts
npm run dev
```

Run `npm run build` and `npm run preview` in the same directory to inspect the
production site under `/stellar/`. The GitHub Pages artifact contains only
`.vitepress/dist/`. Pull requests validate both languages without publishing.

## Checking examples

On Linux, use GCC 13 or newer and Python 3. From the repository root, check
out the preview headers alongside the working tree and run the verifier.

```sh
git worktree add --detach ../stellar-preview 9f4dbfb8816db56fd59285a476ecdcb8051f7a04
python3 docs/verify.py --preview-include ../stellar-preview/include
```

Fetch the preview commit first if your checkout is shallow. Update the pinned
revision in the workflow and both preview guides together when it changes.

Import the same source into both guides with `<<< @/public/examples/hello.cpp`
and render its output with `<RunOutput name="hello" />`. If output changes,
run the executable again, update `site/results.json` with its stdout without
the final newline, and capture the terminal in `site/public/output/hello.png`.
Check the screenshot against the accessible text before submitting changes.
