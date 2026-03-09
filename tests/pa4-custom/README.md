
## Regular Programs

##### Failing
./etac --irrun --irgen ../tests/pa4-custom/multireturn.eta

##### Passing
./etac --irrun --irgen ../tests/pa4-custom/globals.eta \
../tests/pa4-custom/short-circuit.eta \
../tests/pa4-custom/arrays-simple.eta \
../tests/pa4-custom/booleans.eta \
../tests/pa4-custom/arrays.eta \
../tests/pa4-custom/merge-sort.eta \
../tests/pa4-custom/ack.eta \
../tests/pa4-custom/ex01.eta \
../tests/pa4-custom/primes.eta \
../tests/pa4-custom/arrays/string-literal-array-literal.eta

## User-Input Programs


##### Failing
echo "67" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt-finder-input.eta
echo "2147483647" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt_finder.eta
echo "2147483648" | ./etac --irrun --irgen ../tests/pa4-custom/sqrt_finder.eta
echo "67" | ./etac --irrun --irgen ../tests/pa4-custom/primes-input.eta  
echo "5" | ./etac --irrun --irgen ../tests/pa4-custom/factorial-input.eta
./etac --irrun --irgen ../tests/pa4-custom/merge-sort-input.eta

##### Passing