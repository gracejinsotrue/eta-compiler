#!/usr/bin/env python3
"""
Verify .parsed outputs against .parsedsol canonical solutions.

Compares files ignoring whitespace/indentation differences.
For error messages (lines matching "N:N error:..."), compares exactly (no whitespace stripping).
For S-expressions, tokenizes and compares token-by-token to ignore formatting differences.

Usage:
    python3 verify_parsed.py [--sol-dir pa2/] [--parsed-dir parsedoutputs/] [--verbose]
    EXAMPLE: python3 verify_parsed.py --sol-dir ../pa2/ --parsed-dir ../parsedoutputs/ --verbose
"""

import argparse
import os
import re
import sys
import difflib


def tokenize_sexp(text: str) -> list[str]:
    """
    Tokenize an S-expression into a list of tokens.
    Handles parentheses, quoted strings (with escapes), and atoms.
    """
    tokens = []
    i = 0
    while i < len(text):
        c = text[i]
        # skip whitespace
        if c in ' \t\n\r':
            i += 1
            continue
        # parens are their own tokens
        if c == '(' or c == ')':
            tokens.append(c)
            i += 1
            continue
        # double-quoted string: capture entire thing including quotes
        if c == '"':
            j = i + 1
            while j < len(text):
                if text[j] == '\\':
                    j += 2  # skip escaped char
                elif text[j] == '"':
                    j += 1
                    break
                else:
                    j += 1
            tokens.append(text[i:j])
            i = j
            continue
        # single-quoted char literal
        if c == "'":
            j = i + 1
            while j < len(text):
                if text[j] == '\\':
                    j += 2
                elif text[j] == "'":
                    j += 1
                    break
                else:
                    j += 1
            tokens.append(text[i:j])
            i = j
            continue
        # atom: anything else until whitespace or paren
        j = i
        while j < len(text) and text[j] not in ' \t\n\r()':
            j += 1
        tokens.append(text[i:j])
        i = j
    return tokens


def is_error_line(text: str) -> bool:
    """Check if text is an error message (format: line:col error:...)"""
    return bool(re.match(r'^\d+:\d+\s+error:', text.strip()))


def compare_files(sol_path: str, parsed_path: str, verbose: bool = False) -> tuple[bool, str]:
    """
    Compare a .parsedsol file with a .parsed file.
    Returns (passed, detail_message).
    """
    with open(sol_path, 'r') as f:
        sol_text = f.read().strip()
    with open(parsed_path, 'r') as f:
        parsed_text = f.read().strip()

    # Handle empty outputs
    if not sol_text and not parsed_text:
        return True, ""
    if not parsed_text:
        return False, f"  Expected output but .parsed file is empty\n  Expected: {sol_text[:120]}..."
    if not sol_text:
        return False, f"  Expected empty output but got: {parsed_text[:120]}..."

    # Error messages: compare exact text (just strip trailing whitespace)
    if is_error_line(sol_text):
        sol_norm = sol_text.strip()
        parsed_norm = parsed_text.strip()
        if sol_norm == parsed_norm:
            return True, ""
        else:
            return False, f"  Error message mismatch:\n  Expected: {sol_norm}\n  Got:      {parsed_norm}"

    # S-expression: tokenize and compare
    sol_tokens = tokenize_sexp(sol_text)
    parsed_tokens = tokenize_sexp(parsed_text)

    if sol_tokens == parsed_tokens:
        return True, ""

    # Build a readable diff
    detail = "  Token-level diff (ignoring whitespace):\n"
    # Find first difference
    min_len = min(len(sol_tokens), len(parsed_tokens))
    first_diff = min_len  # default: lengths differ
    for idx in range(min_len):
        if sol_tokens[idx] != parsed_tokens[idx]:
            first_diff = idx
            break

    # Show context around first difference
    start = max(0, first_diff - 5)
    end = min(max(len(sol_tokens), len(parsed_tokens)), first_diff + 10)

    detail += f"  First difference at token index {first_diff}:\n"
    detail += f"  Expected tokens [{start}:{end}]: {' '.join(sol_tokens[start:end])}\n"
    detail += f"  Got tokens      [{start}:{end}]: {' '.join(parsed_tokens[start:end])}\n"

    if len(sol_tokens) != len(parsed_tokens):
        detail += f"  Token count: expected {len(sol_tokens)}, got {len(parsed_tokens)}\n"

    if verbose:
        # Full unified diff of token lists
        diff = difflib.unified_diff(
            [f"{i:4d}: {t}" for i, t in enumerate(sol_tokens)],
            [f"{i:4d}: {t}" for i, t in enumerate(parsed_tokens)],
            fromfile='expected',
            tofile='actual',
            lineterm=''
        )
        diff_lines = list(diff)
        if diff_lines:
            detail += "  Full token diff:\n"
            for line in diff_lines[:50]:  # cap at 50 lines
                detail += f"    {line}\n"

    return False, detail


def main():
    parser = argparse.ArgumentParser(description="Verify .parsed outputs against canonical .parsedsol solutions")
    parser.add_argument('--sol-dir', default='pa2/', help='Directory containing .eta and .parsedsol files')
    parser.add_argument('--parsed-dir', default='parsedoutputs/', help='Directory containing .parsed output files')
    parser.add_argument('--verbose', '-v', action='store_true', help='Show full token diffs on failure')
    args = parser.parse_args()

    sol_dir = args.sol_dir
    parsed_dir = args.parsed_dir

    # Find all .parsedsol files
    sol_files = {}
    for f in os.listdir(sol_dir):
        if f.endswith('.parsedsol'):
            base = f.removesuffix('.parsedsol')
            sol_files[base] = os.path.join(sol_dir, f)

    if not sol_files:
        print(f"No .parsedsol files found in {sol_dir}")
        sys.exit(1)

    passed = 0
    failed = 0
    skipped = 0
    failures = []

    for base in sorted(sol_files):
        sol_path = sol_files[base]
        parsed_path = os.path.join(parsed_dir, f"{base}.parsed")

        if not os.path.exists(parsed_path):
            print(f"⚠️  {base:20s}  SKIP (no .parsed file)")
            skipped += 1
            continue

        ok, detail = compare_files(sol_path, parsed_path, verbose=args.verbose)
        if ok:
            print(f"✅ {base:20s}  PASS")
            passed += 1
        else:
            print(f"❌ {base:20s}  FAIL")
            if detail:
                print(detail)
            failed += 1
            failures.append(base)

    # Check for .parsed files with no corresponding .parsedsol
    parsed_bases = set()
    for f in os.listdir(parsed_dir):
        if f.endswith('.parsed'):
            parsed_bases.add(f.removesuffix('.parsed'))
    extra = parsed_bases - set(sol_files.keys())
    for base in sorted(extra):
        print(f"⚠️  {base:20s}  NO CANONICAL SOLUTION (extra .parsed file)")

    # Summary
    total = passed + failed + skipped
    print(f"\n{'='*50}")
    print(f"Results: {passed} passed, {failed} failed, {skipped} skipped out of {total}")
    if failures:
        print(f"Failed tests: {', '.join(failures)}")
    print(f"{'='*50}")

    sys.exit(1 if failed > 0 else 0)


if __name__ == '__main__':
    main()