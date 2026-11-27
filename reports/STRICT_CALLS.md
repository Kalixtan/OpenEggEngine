# Strict call diagnostics

Retail returns null when a missing member is called. OpenEgg's strict mode
also warns when a missing member corresponds to an unimplemented native
binding. Entity and process handles can contain script-defined methods, so
matching a name against every native class caused false warnings.

Strict checks now use the PS3 registration tables for ENTITY (38 methods),
ENTITYBASE (50 methods) and PROCESS (14 methods). Other classes keep their
existing checks. A retail comparison covered six unrelated names on entities,
four on processes, and a defined script callback. All matched. A missing
registered ENTITYBASE method still produced a strict warning. The existing
entity-owner probe matched 26/26 readings, and the tutorial boot smoke test
passed. This does not establish parity for every script or native binding.
