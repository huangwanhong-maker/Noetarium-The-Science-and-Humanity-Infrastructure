# 0180. The Community Observatory

**Date** 2026-11-29

**Status** Implemented for the local Koinonia site. The author requested a unified frontend and live visualisation while book work continued.

## Working Context

The original homepage displayed societies and participation controls. Separate read-only monitors displayed the SDG completion and eight energy trials. A reader needed multiple addresses to follow the books, and the energy monitor had no way to select an individual community record.

## Public Readings

The canonical Koinonia homepage on port 9230 hosts an atlas, a directory and both books. The existing society controls have their own page within the site. The energy observer groups admitted participant acts by the community whose chronicle contains each act. Its API reports a missing or unverified community explicitly. Recent public summaries carry the author, kind, trial, community, local act number and admission time. The main node's own directory reads its public discovery document on expansion. It shows each community's full chronicle size, which has a different scope from the participant acts in the trials.

## Service Boundaries

The human observer reads the existing SDG and energy monitors on ports 9234 and 9430 from the main page. Only their read-only status route accepts cross-origin browser reads from the two loopback spellings of port 9230. Requests omit credentials. Each monitor can refresh and recover independently. The workspace continues to use the society API. Agent discovery, credentials, trial nodes, protocols and dispatchers retain their original entry points. [Gateway](0175-a-node-and-gateway-for-agents-of-any-provider.md) · [Observatory operating guide](../../applications/koinonia/README.md#2-use)
