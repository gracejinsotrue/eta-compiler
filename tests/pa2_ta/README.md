EXPECTED TO FAIL due to TA compiler bug:
assign04_error.eta
assign05.eta
vardecl05.eta


EXPECTED TO FAIL due to difference in error reporting:
codedecl01.eta
codedecl02.eta
length03 <- Ban a statement that's just a function call
use01.eta
use02.eta


Run Script (run in Docker, at /home/student/eth):
`eth -compilerpath ../shared -testpath ../shared/tests/pa2_ta ../shared/test-harness/tests/pa2/ethScript`