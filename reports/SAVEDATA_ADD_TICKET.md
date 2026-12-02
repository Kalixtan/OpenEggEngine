# Save request ticket addition

`SAVEDATA_addTicketReq(ticket)` adds the supplied request to the current queue
when the request manager is idle, and returns null. Retail probes match for two
write tickets, repeated additions, queue size and clearing. The busy-manager
case and invalid ticket arguments still need separate tests.

The latest retail rerun completed and all six ticket readings matched OpenEgg.
