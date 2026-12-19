###block_green_start
**Recommended**

- Pick the control by name and set only the business properties it needs; all use imperative setters and signals.
###block_green_end

###block_orange_start
**Warning**

- Grids and channel rows obey finite parent width; constrain the container instead of widening the form into horizontal scrolling.
###block_orange_end

- Date/time, colour, shortcut, search, tag, pagination, rating, skeleton, stepper, navigation and form helpers all expose explicit setters and state signals, with no binding expressions.