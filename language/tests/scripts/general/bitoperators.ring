? "Start"

x = 10 ** 308
i = x * 10		# Infinity
n = i - i		# NaN
big = 10 ** 300

try ? 5 & big   catch ? "Error: 5 & big"    done
try ? big | 1   catch ? "Error: big | 1"    done
try ? n ^ 1     catch ? "Error: n ^ 1"      done
try ? ~i        catch ? "Error: ~i"         done
try ? 1 << n    catch ? "Error: 1 << n"     done

? 1 << 10
? 1024 >> 3
? 2 ** 62 >> 61

? "Done"
