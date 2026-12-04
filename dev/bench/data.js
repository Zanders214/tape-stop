window.BENCHMARK_DATA = {
  "lastUpdate": 1796391564651,
  "repoUrl": "https://github.com/ZandersAudio/tape-stop",
  "entries": {
    "Tape Stop DSP": [
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6c689129a8851f7b91604a6023de72702882ffbc",
          "message": "Merge pull request #9 from Zanders214/feat/perf-dashboard\n\nPerformance benchmark + trend dashboard (nanobench)",
          "timestamp": "2026-06-25T19:52:30+03:00",
          "tree_id": "71b6089eab7369113a3e53f8837a251de1980fcd",
          "url": "https://github.com/Zanders214/tape-stop/commit/6c689129a8851f7b91604a6023de72702882ffbc"
        },
        "date": 1782406548672,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 18652.319,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.175,
            "unit": "%"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "87b68cb6ff874a1c4458f963dff6412aae96750e",
          "message": "Merge pull request #10 from Zanders214/feat/dsp-pow-cache\n\nSkip per-sample std::pow in the DSP steady state",
          "timestamp": "2026-06-25T20:55:48+03:00",
          "tree_id": "1e321571df990aed325cee2ece80ddc12db8cb2f",
          "url": "https://github.com/Zanders214/tape-stop/commit/87b68cb6ff874a1c4458f963dff6412aae96750e"
        },
        "date": 1782410447672,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4040.08,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.038,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4851.244,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": false,
          "id": "87b68cb6ff874a1c4458f963dff6412aae96750e",
          "message": "Merge pull request #10 from Zanders214/feat/dsp-pow-cache\n\nSkip per-sample std::pow in the DSP steady state",
          "timestamp": "2026-06-25T20:55:48+03:00",
          "tree_id": "1e321571df990aed325cee2ece80ddc12db8cb2f",
          "url": "https://github.com/Zanders214/tape-stop/commit/87b68cb6ff874a1c4458f963dff6412aae96750e"
        },
        "date": 1782997252059,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4073.123,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.038,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4884.408,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "c0fe0ecc8eb14374b20bcc08e8f25207af5f857b",
          "message": "Merge pull request #11 from Zanders214/feat/macos-installer\n\nAdd macOS .pkg installer build script",
          "timestamp": "2026-07-02T15:24:02+02:00",
          "tree_id": "593ee778790de5894e277adc15568719c06e1d1b",
          "url": "https://github.com/Zanders214/tape-stop/commit/c0fe0ecc8eb14374b20bcc08e8f25207af5f857b"
        },
        "date": 1782998830496,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4398.478,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.041,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 5007.679,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": false,
          "id": "c0fe0ecc8eb14374b20bcc08e8f25207af5f857b",
          "message": "Merge pull request #11 from Zanders214/feat/macos-installer\n\nAdd macOS .pkg installer build script",
          "timestamp": "2026-07-02T15:24:02+02:00",
          "tree_id": "593ee778790de5894e277adc15568719c06e1d1b",
          "url": "https://github.com/Zanders214/tape-stop/commit/c0fe0ecc8eb14374b20bcc08e8f25207af5f857b"
        },
        "date": 1782999245833,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4035.263,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.038,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4860.21,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "3f7d126816c007bac7d097e436b0e9bc75dbcfd2",
          "message": "Merge pull request #12 from Zanders214/docs/ci-readme-accuracy\n\ndocs: correct stale CI description (build is Windows-only)",
          "timestamp": "2026-07-02T15:33:44+02:00",
          "tree_id": "9247091314679f32d3d7ad2f03cb42350cdcf3dc",
          "url": "https://github.com/Zanders214/tape-stop/commit/3f7d126816c007bac7d097e436b0e9bc75dbcfd2"
        },
        "date": 1782999417982,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4062.132,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.038,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4861.008,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a231d8affe3cfed3dacb2bc98420c6d51247b038",
          "message": "Merge pull request #13 from Zanders214/fix/resume-pitch-squeal\n\nFix high-pitched squeal when resuming quickly from a tape stop",
          "timestamp": "2026-07-04T02:22:10+02:00",
          "tree_id": "41ab0c92978e2418f74b29c3b40561c64cd19ad8",
          "url": "https://github.com/Zanders214/tape-stop/commit/a231d8affe3cfed3dacb2bc98420c6d51247b038"
        },
        "date": 1783124724663,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4685.081,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.044,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 5229.779,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "939a93d6853219b2c62120e4ddac7b99c8a93a56",
          "message": "Merge pull request #14 from Zanders214/dev\n\ntomain",
          "timestamp": "2026-07-04T02:29:06+02:00",
          "tree_id": "41ab0c92978e2418f74b29c3b40561c64cd19ad8",
          "url": "https://github.com/Zanders214/tape-stop/commit/939a93d6853219b2c62120e4ddac7b99c8a93a56"
        },
        "date": 1783125136886,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4697.394,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.044,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 5228.14,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "699ee89622d20f4204eb769c8cec17ef9b332d19",
          "message": "Merge pull request #15 from Zanders214/feat/zanders-rack-look\n\nGive Tape Stop the Zanders rack look, in light, dark and Auto",
          "timestamp": "2026-11-29T20:58:14+01:00",
          "tree_id": "8da8b631e8e42503e491f0c8038b3730a5967caf",
          "url": "https://github.com/Zanders214/tape-stop/commit/699ee89622d20f4204eb769c8cec17ef9b332d19"
        },
        "date": 1795982458856,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2593.584,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.024,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3222.479,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "bd8e5498c8a189490f79938f234696e29bf099be",
          "message": "Merge pull request #16 from Zanders214/fix/sonar-code-smells\n\nClear the open SonarCloud findings on dev",
          "timestamp": "2026-11-30T10:17:13+01:00",
          "tree_id": "122617108af56569681fa70038e827d9a7e139a6",
          "url": "https://github.com/Zanders214/tape-stop/commit/bd8e5498c8a189490f79938f234696e29bf099be"
        },
        "date": 1796030383947,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2140.857,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.02,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2678.689,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "b25efc6f1674748b69dd7907f81acee8e5e8ea47",
          "message": "Merge pull request #17 from Zanders214/feat/presets\n\nAdd presets and redraw the transport as a reel-to-reel",
          "timestamp": "2026-12-01T14:12:00+01:00",
          "tree_id": "f1bde62dd2edd7ec24ed938458cb4166bf105cd1",
          "url": "https://github.com/Zanders214/tape-stop/commit/b25efc6f1674748b69dd7907f81acee8e5e8ea47"
        },
        "date": 1796130894260,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2648.633,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.025,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3661.389,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "3b2f92f8f4564661d681377521685860f28d282e",
          "message": "Merge pull request #18 from Zanders214/feat/presets\n\nAdd a user manual",
          "timestamp": "2026-12-01T15:12:29+01:00",
          "tree_id": "f2e495b1623d328d6a8337e9ee422bff09f95d3b",
          "url": "https://github.com/Zanders214/tape-stop/commit/3b2f92f8f4564661d681377521685860f28d282e"
        },
        "date": 1796134573998,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3032.589,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.028,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3751.637,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ccea008723cc1ae850d9585a19c4d7540a5b2c20",
          "message": "Merge pull request #19 from Zanders214/dev\n\nRelease: the Zanders rack look, presets and a user manual",
          "timestamp": "2026-12-01T15:22:27+01:00",
          "tree_id": "f2e495b1623d328d6a8337e9ee422bff09f95d3b",
          "url": "https://github.com/Zanders214/tape-stop/commit/ccea008723cc1ae850d9585a19c4d7540a5b2c20"
        },
        "date": 1796135143834,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2342.199,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.022,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2923.109,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "71b1e96d35c0e1340cfdc584d0dd65ddf519046e",
          "message": "Merge pull request #20 from Zanders214/chore/release-0.2.0\n\nBump the version to 0.2.0",
          "timestamp": "2026-12-01T15:46:09+01:00",
          "tree_id": "b109546781d134c82cfff3e7fc7fdc0467ec5a58",
          "url": "https://github.com/Zanders214/tape-stop/commit/71b1e96d35c0e1340cfdc584d0dd65ddf519046e"
        },
        "date": 1796136671646,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3537.553,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.033,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4401.515,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "86e44f0ecf7b3b5b37656a501e8be60d335d460a",
          "message": "Merge pull request #21 from Zanders214/dev\n\nRelease v0.2.0",
          "timestamp": "2026-12-01T16:20:50+01:00",
          "tree_id": "b109546781d134c82cfff3e7fc7fdc0467ec5a58",
          "url": "https://github.com/Zanders214/tape-stop/commit/86e44f0ecf7b3b5b37656a501e8be60d335d460a"
        },
        "date": 1796138759308,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2354.088,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.022,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2909.283,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ef2c82495671a57507f8946d7e123253559abc89",
          "message": "Merge pull request #22 from Zanders214/ci/bench-same-runner-on-push\n\nCI: compare a push's benchmark with the commit before, on the same runner",
          "timestamp": "2026-12-01T16:21:00+01:00",
          "tree_id": "62940d93ec143fdd107767956a20ef940d039e0f",
          "url": "https://github.com/Zanders214/tape-stop/commit/ef2c82495671a57507f8946d7e123253559abc89"
        },
        "date": 1796138891524,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2342.467,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.022,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2979.335,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "2c5d05e3dcdd51c9c1549ceda537b98a8a12149b",
          "message": "Merge pull request #23 from ZandersAudio/fix/spinup-snap-nan\n\nFix Spin Up after a long hold, the Snap click, and NaN presets",
          "timestamp": "2026-12-02T11:26:58+01:00",
          "tree_id": "3302e108b5dbed917608198a086f126988478ce7",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/2c5d05e3dcdd51c9c1549ceda537b98a8a12149b"
        },
        "date": 1796207529664,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2859.423,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.027,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3316.215,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "55e4417f4814e460bdd33d8993905dd9f46f8a18",
          "message": "Merge pull request #24 from ZandersAudio/fix/preset-minor-issues\n\nFix the minor preset issues from the review",
          "timestamp": "2026-12-02T11:35:08+01:00",
          "tree_id": "67c5e9a2ceae4d6690e510b4bd7368b157f5c49a",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/55e4417f4814e460bdd33d8993905dd9f46f8a18"
        },
        "date": 1796208107145,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3929.683,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.037,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4440.107,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "20838be38fe6386204eaaf13d7226c2aa6d74aff",
          "message": "Merge pull request #26 from ZandersAudio/chore/release-0.2.1\n\nBump the version to 0.2.1",
          "timestamp": "2026-12-02T11:47:04+01:00",
          "tree_id": "e283202e3e15fa7f92ccd789635fd42bc7ed2430",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/20838be38fe6386204eaaf13d7226c2aa6d74aff"
        },
        "date": 1796208850156,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3927.709,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.037,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4408.68,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "ffa9e2cefd463154e9989ba5fe85872eaf1b94f5",
          "message": "Merge pull request #25 from ZandersAudio/dev\n\nRelease: Spin Up, Snap and preset fixes",
          "timestamp": "2026-12-02T11:55:30+01:00",
          "tree_id": "e283202e3e15fa7f92ccd789635fd42bc7ed2430",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/ffa9e2cefd463154e9989ba5fe85872eaf1b94f5"
        },
        "date": 1796209330211,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3947.76,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.037,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4425.595,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "5685642ccdf903b56d5673f5f77c9c938a1b310c",
          "message": "Merge pull request #27 from ZandersAudio/claude/installers-uninstall\n\nAdd uninstallers for macOS and Windows, run on macOS 10.13",
          "timestamp": "2026-12-02T16:21:48+01:00",
          "tree_id": "4ea79d7be2916b19f733d04c8761f967f3993933",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/5685642ccdf903b56d5673f5f77c9c938a1b310c"
        },
        "date": 1796225293741,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2863.351,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.027,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3306.218,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "b76e3f29255dab3b2608bcfcbd198b5dcb1daffb",
          "message": "Merge pull request #28 from ZandersAudio/dev\n\nRelease: uninstallers, Windows installer and macOS 10.13",
          "timestamp": "2026-12-02T17:37:41+01:00",
          "tree_id": "4ea79d7be2916b19f733d04c8761f967f3993933",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/b76e3f29255dab3b2608bcfcbd198b5dcb1daffb"
        },
        "date": 1796229839915,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3223.086,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.03,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3669.704,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "4f06791f2e96ee739e549120c6ae44da686671e6",
          "message": "Merge pull request #29 from ZandersAudio/claude/aax\n\nAdd an AAX plug-in for Pro Tools",
          "timestamp": "2026-12-03T17:24:53+01:00",
          "tree_id": "8db58a9376618dfab94e102a058284585772f649",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/4f06791f2e96ee739e549120c6ae44da686671e6"
        },
        "date": 1796315404653,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2869.475,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.027,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3304.976,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "86955347c3a7816b888da165bde27267bb82e014",
          "message": "Merge pull request #30 from ZandersAudio/dev\n\nRelease: AAX for Pro Tools",
          "timestamp": "2026-12-03T18:55:15+01:00",
          "tree_id": "8db58a9376618dfab94e102a058284585772f649",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/86955347c3a7816b888da165bde27267bb82e014"
        },
        "date": 1796320837331,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2608.585,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.024,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2910.392,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "9a775401a387882861d893d9e95dd021a48f2107",
          "message": "Merge pull request #31 from ZandersAudio/claude/magical-hawking-2b8aca\n\nAdd tempo sync: Stop and Start in note values",
          "timestamp": "2026-12-04T00:59:22+01:00",
          "tree_id": "54fdf9f7da4393fe6628832e33717c6fc685da2a",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/9a775401a387882861d893d9e95dd021a48f2107"
        },
        "date": 1796342714218,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2609.877,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.024,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 2962.098,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "6abc950823986a8dd24ddfced3aff89d08a1e7e7",
          "message": "Merge pull request #34 from ZandersAudio/claude/tape-stop-restart-glitch-f64987\n\nSmooth the end of a Spin Up restart",
          "timestamp": "2026-12-04T01:13:59+01:00",
          "tree_id": "28ab5366ca62eaecc31104439036a87666115355",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/6abc950823986a8dd24ddfced3aff89d08a1e7e7"
        },
        "date": 1796343634335,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 4222.663,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.04,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 4881.678,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "a55ec11f02cd29361d7197eb4cd38fedc9835749",
          "message": "Merge pull request #33 from ZandersAudio/claude/version-0.3.0\n\nBump the version to 0.3.0",
          "timestamp": "2026-12-04T01:16:52+01:00",
          "tree_id": "2dd794bb7c509916d64fed44f96a10f6ca6c2d77",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/a55ec11f02cd29361d7197eb4cd38fedc9835749"
        },
        "date": 1796343726996,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 3154.096,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.03,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3681.204,
            "unit": "ns/block"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "152227414+Zanders214@users.noreply.github.com",
            "name": "Dennis Zanders",
            "username": "Zanders214"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "88db3f71ac65fbf2b4bbaea25354bce1555853a7",
          "message": "Merge pull request #32 from ZandersAudio/dev\n\nRelease 0.3.0: tempo sync and a smoother Spin Up",
          "timestamp": "2026-12-04T14:33:36+01:00",
          "tree_id": "2dd794bb7c509916d64fed44f96a10f6ca6c2d77",
          "url": "https://github.com/ZandersAudio/tape-stop/commit/88db3f71ac65fbf2b4bbaea25354bce1555853a7"
        },
        "date": 1796391564218,
        "tool": "customSmallerIsBetter",
        "benches": [
          {
            "name": "processBlock",
            "value": 2819.246,
            "unit": "ns/block"
          },
          {
            "name": "DSP load @48k/512",
            "value": 0.026,
            "unit": "%"
          },
          {
            "name": "processBlock (running)",
            "value": 3195.667,
            "unit": "ns/block"
          }
        ]
      }
    ]
  }
}