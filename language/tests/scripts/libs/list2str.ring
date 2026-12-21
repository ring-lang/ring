? "Start"

aTests = [ 
           [], 
           [["x"], "a", "b"], 
           ["a", ["x"], "b"], 
           ["a", "", "b"], 
           ["", "a"], 
           [1, 2.5, "z"], 
           [["x"], ["y"]], [[]], ["a", "b", "c"] 
         ]

for i = 1 to len(aTests)
	try
		? "" + i + ": " + str2hex(list2str(aTests[i]))
	catch
		? "" + i + ": Error: " + cCatchError
	done
next

try ? str2hex(list2str(["a", "b", "c"], 2))    catch ? "Error: " + cCatchError done
try ? str2hex(list2str(["a", "b", "c"], 2, 3)) catch ? "Error: " + cCatchError done
try ? str2hex(list2str([], 1))                 catch ? "Error: " + cCatchError done
try ? str2hex(list2str(["a"], 2))              catch ? "Error: " + cCatchError done

? "Done"
