? "Start"

g = NULL
test()

? fread(g,5)	

? "Done"

func test

	write("data.txt","hello world")
	write("other.txt","OTHER FILE")

	fp  = fopen("data.txt","r")
	fp2 = freopen("data.txt","r",fp)

	fclose(fp2)

	g = fopen("other.txt","r")	

	fp = 0				
