"""M1 exact scalar conversion in eval, recursive and retained-value paths."""

import math
import sys

import pytest

import liv8


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")


def test_utf16_preserves_surrogates_bom_pairs_and_distinct_keys():
    source = r'''({"\ud800":"\udc00","\ud801":"\ud801","\ufffd":"\ufffd",
                  "\ufeffkey":"\ufeff","\u0000":"\ud83d\ude00", 0:"", [Symbol()]:5})'''
    expected = {"\ud800": "\udc00", "\ud801": "\ud801", "\ufffd": "\ufffd",
                "\ufeffkey": "\ufeff", "\0": "😀", "0": ""}
    with liv8.JSContext() as ctx:
        assert ctx.eval(source, to_py=True) == expected
        assert ctx.eval(source).to_py() == expected
        assert ctx.eval(r'"\ud800\u0000\udc00"') == "\ud800\0\udc00"
        assert ctx.eval(r'"\ufeff"') == "\ufeff"


@pytest.mark.parametrize("exponent", [63, 64, 128, 1023])
def test_integral_number_has_no_signed_int64_cutoff(exponent):
    with liv8.JSContext() as ctx:
        expected = 2 ** exponent
        result = ctx.eval(f"2 ** {exponent}")
        assert type(result) is int and result == expected
        numbers = ctx.eval(f"[2 ** {exponent}, -(2 ** {exponent}), -0, 1.25]").to_py()
        assert all(type(value) is int for value in numbers[:2])
        assert numbers[:2] == [expected, -expected]
        assert math.copysign(1, numbers[2]) == -1
        assert numbers[3] == 1.25


def test_bigint_conversion_is_independent_of_decimal_digit_limit():
    limit = sys.get_int_max_str_digits()
    with liv8.JSContext() as ctx:
        source = "(10n**5000n + (1n<<64n) + 7n)"
        number = 10**5000 + (1 << 64) + 7
        assert ctx.eval(source) == number
        assert ctx.eval("-" + source, to_py=True) == -number
        array = f"[0n, -1n, (1n<<64n)-1n, {source}, -{source}]"
        expected = [0, -1, (1 << 64) - 1, number, -number]
        assert ctx.eval(array, to_py=True) == expected
        assert ctx.eval(array).to_py() == expected
    assert sys.get_int_max_str_digits() == limit
