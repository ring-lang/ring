? "Start"

Test("01/01/2000", "01/01/1999")
Test("31/12/9999", "01/01/0001")
Test("03/05/1899", "16/02/1969")
Test("01/03/1900", "28/02/1900")
Test("29/02/2000", "28/02/2000")

? "Done"

func Test cDate1, cDate2
	try
		? diffdays(cDate1, cDate2)
	catch
		? "ERROR"
	done
