# Changelog

## 0.7.0-rc.1

- Register up to eight known ordinary D3D12 command signatures for faster forwarding. Retract each entry when its owner releases the lifetime marker. Fall back to the original check on a miss.
- Keep the mesh placeholder guard. Preserve submission counters while removing recurring log writes from the ordinary path.
- Reduce bookkeeping after unrelated resource decodes. Preserve later eligible lighting edits.
- Distribute one combined fix in two mutually exclusive packages. The standalone loader has been verified in game. The me3 loader passed isolated and duplicate-loader checks.
- See [verification scope](docs/TESTING.md) for results and outstanding tests.

## Earlier development

- 0.6 combined the startup and lighting fixes in each loader.
- 0.5c.1 adjusted five rows of the PC lighting table in memory.
- 0.4 supported standalone and me3 startup guards.
