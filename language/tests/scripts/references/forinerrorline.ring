# Author: Ilir Librun
# Revised by Fayed

# In previous Ring versions, Ring VM produced a runtime error in this sample
# Starting from Ring 1.29 using a better (For-In) implementation 
# Ring terminates the loop (As expected) instead of producing an error

? :start

a = [ref(a),2,3]

? :before
for e in a[1]    
        a = NULL
next
? :after

if isNULL(a) raise("Expected Error!") ok

