# Produce Syntax Error

f = func (a, b {
	return a + b
}

? call f(1, 2)
