# Initialize the loop counter and running total.
count = 0
total = 0

while count < 3:
	count += 1
	total += count

for value in [1, 2, 3]:  # Iterate over a list literal.
	total += value

for i in range(3):
	for j in range(1, 4):
		# Compare the two loop variables.
		if i < j:
			total += i + j
		elif i == j:
			total += 1
		else:
			total -= 1
result = total

while count > 0:
	for step in range(4, 0, -2):
		total += step
	count -= 1

if total > result:
	while count < 2:
		count += 1
		total += count

# This is a comment