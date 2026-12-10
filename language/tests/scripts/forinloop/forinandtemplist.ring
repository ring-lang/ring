# Shared by Youssef Saeed

func main
	s = ""
	for i = 1 to 300
		s += "cpu 1 2 3 4 5 6 7 8\n"
	next
	n = 0
	for scan = 1 to 500
		for line in str2list(s)          # iterable is a temporary list
			n += len(line)
		next
	next
	? n