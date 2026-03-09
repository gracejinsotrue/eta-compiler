
## Regular Programs

##### Failing
./etac --irrun --irgen ../tests/pa4-custom/merge-sort.eta
./etac --irrun --irgen ../tests/pa4-custom/multireturn.eta



##### Passing
./etac --irrun --irgen ../tests/pa4-custom/globals.eta && 
./etac --irrun --irgen ../tests/pa4-custom/short-circuit.eta &&
./etac --irrun --irgen ../tests/pa4-custom/arrays-simple.eta &&
./etac --irrun --irgen ../tests/pa4-custom/booleans.eta &&
./etac --irrun --irgen ../tests/pa4-custom/arrays.eta &&
 ./etac --irrun --irgen ../tests/pa4-custom/merge-sort.eta

## User-Input Programs


##### Failing
echo "67" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt-finder-input.eta
echo "2147483647" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt_finder.eta
echo "2147483648" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt_finder.eta
echo "67" | ./etac --irrun --irgen ../tests/pa4-custom/primes-input.eta  
echo "5" | ./etac --irrun --irgen ../tests/pa4-custom/factorial-input.eta
./etac --irrun --irgen ../tests/pa4-custom/merge-sort-input.eta

##### Passing
