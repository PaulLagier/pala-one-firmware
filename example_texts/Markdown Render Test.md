# Markdown Render Test

This file exercises the reader's markdown support. Each section names the feature it tests, so a wrong rendering is easy to spot.

## Emphasis

Plain text, then *italic*, then **bold**, then ***bold italic***. Emphasis can sit inside a word: un*frigging*believable, or **half**way.

Nested styles: **bold with *italic* inside**, and *italic with **bold** inside*.

A long bold span that should wrap across at least one line break on the display, so the style must carry over the soft wrap without being reset: **the quick brown fox jumps over the lazy dog while the paginator decides where this line ends and the next one begins.**

## Literal asterisks

These should stay visible: 2 * 3 = 6, and a lone * between spaces.

An unmatched marker touching a word gets hidden: **this one never closes.

Escaped markers show as-is: \*not italic\* and \*\*not bold\*\*.

* * *

The line above is a scene break, not a list item.

## Headings

### Level three

#### Level four

##### Level five

###### Level six

A paragraph directly after a heading, to check spacing.

## Lists

- First bullet item
- Second bullet item, long enough to wrap onto a second line so the hanging indent is visible on the display
- Third item with *italic* and **bold**
  - Nested item, two spaces in
  - Another nested item that is also long enough to wrap and should align with its own text, not the parent bullet
    - Third level
- Back to the top level

+ Plus marker
* Asterisk marker

1. Numbered item one
2. Numbered item two, with enough words in it to wrap onto the following line on a small screen
3) Paren-style number
10. Two-digit number, the label is wider

## Quotes

> A single-level quote. It should be indented and the marker should not be drawn.

> > A nested quote, indented two levels.

> A quote with **bold** and *italic* text inside it, long enough to wrap so the indent can be checked on the continuation line.

## Code spans

Inline code keeps its content literal: `**not bold**`, `*not italic*`, and `a_b_c`.

Double backticks allow a backtick inside: ``use `x` here``.

## Links and images

A link shows only its text: [Pala firmware](https://example.com/pala).

A link with a title: [CommonMark spec](https://spec.commonmark.org "CommonMark").

An image shows its alt text: ![diagram of the page cache](cache.png).

## Mixed paragraph

The renderer resolves markers *byte for byte* into control bytes, so **page offsets**, bookmarks and the `page cache` keep pointing at the raw file. See [the source](https://example.com) for details.

## End

If you reached this line with every section rendered correctly, the test passes.
