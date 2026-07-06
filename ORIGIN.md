# Upstream origin

`src/vendor/git-date.c` was imported from:

- Project: Git
- Repository: https://github.com/git/git
- Commit: `e9019fcafe0040228b8631c30f97ae1adb61bcdc`
- Original path: `date.c`
- Original SHA-256:
  `ee1f260f43aab1c6c79b7688d408eafc511fd1086764cc320771dd8f2972858e`

Local changes to the vendored file:

1. The function-local formatting buffer uses C11 thread-local storage.
2. `dateish_internal_approxidate_at` exposes the upstream parser's
   existing internal deterministic-time entry point to the public wrapper.

Git's internal utility dependencies are replaced by the private files in
`src/internal` and `src/compat.c`. Translation macros currently resolve to
the original English strings, so the library does not require gettext.
