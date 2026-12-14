pragma ComponentBehavior: Bound

/**
 * @brief Heading renderer.
 *
 * Heading text is an inline flow just like a paragraph; reuse the rich-text
 * renderer so links, emphasis, code, and wrapping behave consistently.
 */
MarkInlineText {
    id: root

    headingLevel: root.node && root.node.level > 0 ? root.node.level : 1
}
