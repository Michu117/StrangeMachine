# Contributing

`main` always builds and plays. Work happens in branches and reaches `main` through a pull request.

| Branch | For |
| --- | --- |
| `feature/NAME` | something new |
| `fix/NAME` | a bug |
| `docs/NAME` | documentation only |
| `port/NAME` | a platform, such as `port/windows` |
| `release/VERSION` | the last changes and tests of a release |

1. Start from the newest `main`: `git switch -c fix/NAME origin/main`.
2. Keep one subject in each branch, with its documentation in the same commits.
3. Build and test, see [docs/building.md](docs/building.md) and [docs/lab.md](docs/lab.md). Say in the pull
   request what you tested and what you did not.
4. Merge with a merge commit and keep the branch. Only `docs/` branches are deleted after the merge. Releases are tagged on `main`, as `v1.0.0`.

Everything is in English. Never commit files of the game, generated C++, or pictures and recordings of the
game, and do not copy code from projects with an incompatible licence: see [docs/licensing.md](docs/licensing.md).
Until v0.4.0 the project was built directly on `main`.
