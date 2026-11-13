# Extra Deliverable 1 cases beyond the instructor's sample file.

# Operator precedence: * / % bind tighter than + -
precedence1 = 2 + 3 * 4
precedence2 = 10 - 8 / 2
precedence3 = 1 + 2 % 3 - 4

# Parentheses override precedence
grouped1 = (2 + 3) * 4
grouped2 = ((1 + 2) * (3 - 4)) % 5

# Left associativity
chained = 100 / 10 / 2
mixed = 1 + 2 - 3 + 4 - 5

# Unary sign, including stacked signs
negative = -5
positive = +3.5
double_negative = - -7
unary_in_expression = 4 * -2

# Every augmented assignment operator
counter = 0
counter += 1
counter -= 2
counter *= 3
counter /= 4

# Literals
empty_list = []
nested_list = [1, [2, 3], 4]
trailing_comma = [1, 2, 3,]
float_forms = [1.0, .5, 2e3, 1.5e-2]
truth = False
nothing = None
escaped = "she said \"hi\""

# Implicit line joining inside brackets
spread = [
    1, 2,
    3, 4
]

# Explicit line joining with a backslash
joined = 1 + \
    2

bare_expression = spread
