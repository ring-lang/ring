? "Start"

oState = ring_state_new()
? len(ring_state_stringtokens(oState, "? 1 + 2"))
? len(ring_state_stringtokens(oState, "? 1 + 2"))                     # second call on the same state
aTokens = ring_state_filetokens(oState, "no_such_file_xyz.ring")      # a file that does not exist
? len(aTokens)
ring_state_delete(oState)

? "Done"
