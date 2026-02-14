import os
import subprocess
import difflib
import sys

# Configuration
COMPILER_PATH = "../../build/etac" 
TEST_DIR = "./test-files/"

# Set of files expected to fail compilation (e.g. syntax errors)
EXPECTED_FAILURES = {
    "syntax_error.eta",
    "bad_types.eti",
    # Add filenames here that SHOULD fail
}

def run_test(filename):
    filepath = os.path.join(TEST_DIR, filename)
    
    # Determine expected output extension based on input
    # .eta -> .sexp
    # .eti -> .sexp (Assuming interface files also output s-expressions)
    expected_path = os.path.splitext(filepath)[0] + ".sexp"
    
    # Compiler writes .parsed next to source file (e.g. test-files/foo.parsed)
    generated_output_path = os.path.splitext(filepath)[0] + ".parsed"
    
    # Check if this file is expected to fail
    expect_fail = filename in EXPECTED_FAILURES

    # 1. Run the compiler
    try:
        result = subprocess.run(
            [COMPILER_PATH, "--parse", filepath], 
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True
        )
    except AttributeError:
        # Fallback for older Python versions without subprocess.run
        proc = subprocess.Popen(
            [COMPILER_PATH, "--parse", filepath],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            universal_newlines=True
        )
        stdout, stderr = proc.communicate()
        class Result:
            pass
        result = Result()
        result.returncode = proc.returncode
        result.stdout = stdout
        result.stderr = stderr
    
    # 2. Handle Expected Failures (XFAIL)
    if expect_fail:
        if result.returncode != 0:
            print("✅ {} (XFAIL - Failed as expected)".format(filename))
            return True
        else:
            print("❌ {}: XPASS - Expected failure but compilation succeeded!".format(filename))
            return False

    # 3. Handle Normal Tests (Pass)
    if result.returncode != 0:
        print("❌ {}: Crashed or returned error code {}".format(filename, result.returncode))
        print("   Stderr: {}".format(result.stderr))
        return False

    if not os.path.exists(generated_output_path):
        print("❌ {}: Output file '{}' was not created.".format(filename, generated_output_path))
        return False

    with open(generated_output_path, "r") as f:
        actual_output = f.read().strip()

    # Cleanup
    try:
        os.remove(generated_output_path)
    except OSError:
        pass

    # 4. Check/Create Golden file
    if not os.path.exists(expected_path):
        print("⚠️  {}: No expected output file found. Creating '{}'...".format(filename, expected_path))
        with open(expected_path, "w") as f:
            f.write(actual_output)
        return True

    with open(expected_path, "r") as f:
        expected_output = f.read().strip()

    # 5. Compare
    if actual_output == expected_output:
        print("✅ {}".format(filename))
        return True
    else:
        print("❌ {}: Output mismatch".format(filename))
        
        diff = difflib.unified_diff(
            expected_output.splitlines(), 
            actual_output.splitlines(), 
            fromfile='Expected', 
            tofile='Actual',
            lineterm=''
        )
        for line in diff:
            print(line)
        return False

# Main loop
if not os.path.exists(TEST_DIR):
    print("Error: Test directory '{}' does not exist.".format(TEST_DIR))
    sys.exit(1)

# --- CHANGED: Now looks for both .eta and .eti files ---
files = [f for f in os.listdir(TEST_DIR) if f.endswith(".eta") or f.endswith(".eti")]
files.sort()

if not files:
    print("No .eta or .eti files found in {}".format(TEST_DIR))
    sys.exit(0)

print("Running parser tests on {} files...".format(len(files)))
failed = 0
for f in files:
    if not run_test(f):
        failed += 1

print("-" * 30)
if failed > 0:
    print("FAILED: {}/{} tests failed.".format(failed, len(files)))
    sys.exit(1)
else:
    print("SUCCESS: All tests passed!")