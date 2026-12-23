# Capture a reproducible LMFDB query

Use the [LMFDB API](https://www.lmfdb.org/api/) for small queries. Run one of these examples from the project root after building. The base directory may already exist. Each output directory must be new.

```sh
mkdir -p snapshots
./lfetch snapshots/zeta --label 1-1-1.1-r0-0-0
./lfetch snapshots/characters5 --degree 1 --conductor 5 --primitive 1 --rational 0
./lfetch snapshots/degree2 --degree 2 --conductor 37 --rational 1 --pages 2
```

Choose at least one of `--label`, `--degree` or `--conductor`. All filters apply simultaneously. Labels allow ASCII letters, digits, dots, underscores and hyphens up to 512 characters. Numeric filters accept positive signed 64-bit integers. The optional `--primitive` and `--rational` filters take 0 or 1. Omitting one leaves it unrestricted.

The client requests the L-function table with a fixed projection of identity, arithmetic metadata, zeros, Dirichlet coefficients and Euler factors. The exact request URL appears in the manifest. The client sorts by the database's numeric ID for pagination. Preserve labels and Lhash for comparison between runs because database IDs may change. Cross-page reads do not share a database transaction.

The download path reuses one anonymous 32 MiB mapping. JSON-C allocates additional parsing storage for the current page. The client validates the response envelope, order and requested filters before advancing the cursor. IDs are compared as exact integers through the signed 64-bit maximum. It writes the original response bytes without reformatting numeric fields. The packer performs the separate numerical checks.

## Budgets and failure handling

One page is the default. A page has at most 100 rows. Select 1 to 100 pages and expect a two-second pause between pages. The client accepts up to 32 MiB per decoded response and 256 MiB for all responses combined. Narrow the filter for a large result. Consult the project about bulk data access before attempting collection at scale.

Only the fixed HTTPS endpoint is contacted. Certificate verification is enabled. If needed, choose a trusted CA bundle through `CURL_CA_BUNDLE` or `SSL_CERT_FILE`, in that order. Redirects, non-200 statuses, HTML challenges, malformed responses, conflicting filters, unsorted IDs and inconsistent next links stop the fetch. No URLs from the response are followed. Respect rate limits and challenges. Use a saved API JSON export for offline work when access is unavailable.

Success prints a manifest path and exits 0. Invalid arguments exit 2. A failed fetch, no matching rows or an existing destination exits 1. A successful directory is published using Linux `renameat2(RENAME_NOREPLACE)`. Interruptions can leave a sibling directory with a `.partial.` suffix. Only use the completed directory.

## Verify the capture

Each `page-NNNN.json` preserves the decoded JSON response bytes. The manifest records the URL, receipt time in Unix seconds, start index, row count, length and SHA-256 digest of each nonempty page. Check the capture before reuse.

```sh
(
  cd snapshots/characters5
  jq -er '.pages[] | "\(.sha256)  \(.file)"' manifest.json | sha256sum --check -
  jq '{rows, stop}' manifest.json
)
```

A stop reason of `page_budget` means the last page was full and there may be more results. The other reasons, `short_page` and `empty_page`, describe the last reply from the server. No stop reason establishes completeness of a mathematical family. For reproducibility, keep the snapshot alongside its manifest and record the digest of the resulting mapped image.
