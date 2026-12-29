# Mountains found so far

[日本語](README.md)

![The 13 mountains found so far, and a 14th not yet found. The highest is 1778, just short of height 1779](map_en.png)

Each file is a 7-colouring with no x + y = z in one colour, checked for violations. Compared with each other using [mountain.py](../mountain.py), their likeness is at most 0.38, so all 13 are different mountains. What a mountain is, and how likeness is measured, is defined in the [main page](../README.md#finding-mountains-climbing-mountains).

## How a mountain is built

Colouring directly with 7 colours is hard, so we start with fewer colours and extend step by step.

1. Colour 1 to about 150 with 5 colours, without violations. This is the starting point of a mountain.
2. Copy that colour pattern repeatedly up to about 500, reading it at a fixed stride. Where copying alone would cause a violation, use the 6th colour.
3. Copy the resulting 6-colouring up to about 1700 in the same way, and use the 7th colour where a violation would appear.

In steps 2 and 3 some copied colours are also adjusted, so that no violation remains. Different starting 5-colourings usually lead to different mountains. The same starting point can also lead to different mountains when it is copied differently.

## List

|Height|7-colouring|Starting 5-colouring|
|---:|---|---|
|1778|[own_1778_7colors.txt](../materials/own_1778_7colors.txt)|length 160 ([jump/](../jump/))|
|1753|[1753.txt](1753.txt)|length 154 (not included here)|
|1747|[1747.txt](1747.txt)|length 160|
|1727|[own_1727_7colors.txt](../materials/own_1727_7colors.txt)|—|
|1721|[own_1721_7colors.txt](../materials/own_1721_7colors.txt)|—|
|1717|[own_1717_7colors.txt](../materials/own_1717_7colors.txt)|—|
|1714|[1714.txt](1714.txt)|[length 149](parents/1714.txt)|
|1707|[1707.txt](1707.txt)|[length 152](parents/1707.txt)|
|1705|[1705.txt](1705.txt)|[length 154](parents/1705.txt)|
|1704|[1704.txt](1704.txt)|[length 159](parents/1704.txt)|
|1702|[1702.txt](1702.txt)|[length 156](parents/1702.txt)|
|1701|[1701.txt](1701.txt)|[length 151](parents/1701.txt)|
|1680|[other_1680_7colors.txt](../materials/other_1680_7colors.txt)|—|

"—" means the starting point is not included. A height is the longest length reached so far. The mountains in the low 1700s were measured only briefly, so they may still grow.

## Hints for climbing

- [jump/](../jump/) runs the construction of 1778.
- Changing the 6-colouring in the middle changes the height, even with the same starting 5-colouring. The longest 6-colouring did not always give the highest 7-colouring.
- Besides copying the previous colouring as a single sheet, you can stack several sheets. From one 5-colouring, a single sheet gave a mountain of height 1671, and stacked sheets gave a different one of height 1743.

If you get a longer colouring, [mountain.py](../mountain.py) tells you whether it is the same mountain. If it is a new one, please give it a name.
