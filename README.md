# TLS 1.3 server

Negotiate a restricted TLS 1.3 server handshake over a connected transport using a supplied identity and signer. tlsAcceptIdentity selects SNI and ALPN and returns directional application epochs.

| Package | Compiler | Maturity | Direct package dependencies |
|---|---|---|---|
| `tlsserver@0.1.0` | Clyth V1.0.0 | Experimental | `tlsclient@0.3.0` |

## Install with clythp

Once the official release assets and reviewed registry index are public, run these commands in your application directory. Keep the generated `clyth.lock` with the application's source to pin the package closure.

```sh
registry=https://raw.githubusercontent.com/mali5820k/clythp-public-registry/main/clyth-repo-store.json
clythp --registry "$registry" lock tlsserver@0.1.0 -o clyth.lock
clythp sync clyth.lock --dest .clythp
clythp verify clyth.lock --dest .clythp
```

## Try the example

The example exercises peer signature-algorithm negotiation and Finished verification. The larger HTTPS example in examples/https.clyth also imports web; include web@0.1.0 in its application dependency lock. See the [example source](examples/check-offer.clyth).

Use the installed Clyth V1.0.0 SDK and Python 3.11 or later. Set `CLYTH_OFFLINE_REGISTRY` to the extracted official offline source registry. Run from the repository root.

```sh
python3 tests/check.py --registry "$CLYTH_OFFLINE_REGISTRY"
```

The check compiles the current checkout, exercises the resulting executable and keeps the executable and application license metadata in `.build/check/`. 
The `--sources /path/to/checkouts` option resolves manually downloaded sibling package sources with the exact versions in release.lock and works without clythp.

## Build the example against a locked installation

From this repository, with `clythp` and `clythc` on PATH and the offline source mirror extracted, run the following commands. The public compiler verifies the local installation against `release.lock` before binding the modules.

```sh
mkdir -p .build
clythp --offline --registry "$CLYTH_OFFLINE_REGISTRY" sync release.lock --dest .clythp
clythc build examples/check-offer.clyth --package-lock release.lock --package-dir .clythp -o .build/example
```

## Qualification and dependencies

The working HTTPS example needs the separate native-service-tools signer, backed by OpenSSL. The native signing preview remains experimental. A matched certificate and secret key must be supplied by the operator.

## Reproduce a source release

From a clean checkout, run `python3 build-release.py --out .build/release` with the installed SDK on PATH and a new output directory. See [RELEASING.md](RELEASING.md) for the independent artifact and versioning procedure.

## Licensing & Implementation Provenance

| File | Description |
|---|---|
| [LICENSE](LICENSE) | MIT license covering original Clyth contributions, adaptations, and modifications. |
| [UPSTREAM_PROVENANCE.md](UPSTREAM_PROVENANCE.md) | Technical provenance, pinned upstream commits, original authors, applicable licenses, adapted components, and Clyth-specific modifications. |
| [ExternalLicenses.json](ExternalLicenses.json) | Canonical machine-readable external licensing records, including applicable license texts and copyright notices. |
| [ExternalLicenses.md](ExternalLicenses.md) | Generated human-readable representation of the external licensing records. |

Applicable upstream license terms and copyright notices remain in effect for their respective components. Retain original notices and the generated `.licenses.json` when redistributing compiled modules or applications. Run `python3 scripts/render-licenses.py --check` to verify the local inventory.


### Upstream Acknowledgment & Maintenance Responsibility

Clyth gratefully acknowledges the original developers, maintainers, and contributors whose open-source implementations have contributed to the development of its compiler, standard library, and package ecosystem.

Where an upstream implementation has been ported, translated, or adapted into Clyth, the resulting implementation is independently developed and maintained by the Clyth project. These adaptations are not official upstream releases and do not imply endorsement, affiliation, or maintenance responsibility on the part of the original developers.

Bug reports, feature requests, performance concerns, and support requests specific to Clyth implementations should be directed to the respective Clyth repository rather than to the original upstream maintainers.

All applicable upstream copyrights, licensing terms, and implementation provenance are preserved and acknowledged.
