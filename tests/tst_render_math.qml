import QtQuick
import QtTest
import RenderMark 1.0

// Run this suite against a build configured with JKQTMATH_TEXT_ROOT.
TestCase {
    name: "MathBlock"
    width: 500
    height: 600

    Component {
        id: renderComponent
        RenderMark {
            width: 420
            fitContent: true
            animate: false
        }
    }

    function findMath(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.latex !== undefined && child.error !== undefined)
                out.push(child)
            findMath(child, out)
        }
    }

    function collectText(item, out) {
        if (!item || !item.children)
            return
        for (var i = 0; i < item.children.length; ++i) {
            var child = item.children[i]
            if (child.text !== undefined && child.textFormat !== undefined)
                out.push(child.text)
            collectText(child, out)
        }
    }

    function render(markdown) {
        var item = renderComponent.createObject(this)
        item.markdown = markdown
        wait(120)
        return item
    }

    function test_display_math_dollar() {
        var item = render("$$\nx=\\frac{-b\\pm\\sqrt{b^2-4ac}}{2a}\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitHeight > 0)
        verify(found[0].error === "")
        compare(found[0].latex.indexOf("\\frac") >= 0, true)
        item.destroy()
    }

    function test_display_math_bracket() {
        var item = render("\\[\na^2+b^2=c^2\n\\]")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].error === "")
        item.destroy()
    }

    function test_math_preserves_latex_escapes() {
        var item = render("$$\n\\int_0^1 x^2\\,dx\\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].latex.indexOf("\\,") >= 0)
        item.destroy()
    }

    function test_blockquote_math_has_no_container_markers() {
        var item = render("> $$\nx+y\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        compare(found[0].latex.indexOf(">"), -1)
        verify(found[0].implicitWidth > 0)
        item.destroy()
    }

    function test_fenced_code_is_not_math() {
        var item = render("```\n$$a**b**$$\n```")
        var found = []
        findMath(item, found)
        compare(found.length, 0)
        item.destroy()
    }

    function test_inline_code_is_not_math() {
        var item = render("`$$a**b**$$`")
        var found = []
        findMath(item, found)
        compare(found.length, 0)
        var texts = []
        collectText(item, texts)
        verify(texts.join("").indexOf("$$a**b**$$") >= 0)
        item.destroy()
    }

    function test_indented_code_is_not_math() {
        var item = render("    $$a**b**$$\n")
        var found = []
        findMath(item, found)
        compare(found.length, 0)
        var texts = []
        collectText(item, texts)
        verify(texts.join("").indexOf("$$a**b**$$") >= 0)
        item.destroy()
    }

    function test_link_destination_is_restored() {
        var item = render("[x](https://example.com/$$a$$)")
        var links = item.tree.findAll("link")
        compare(links.length, 1)
        compare(links[0].url, "https://example.com/$$a$$")
        item.destroy()
    }

    function test_oversized_formula_is_bounded() {
        var item = render("$$\n" + "x+".repeat(5000) + "x\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitWidth <= 4096)
        verify(found[0].implicitHeight > 0)
        verify(found[0].implicitHeight <= 4096)
        item.destroy()
    }

    function test_very_wide_formula_is_bounded() {
        var item = render("$$\n\\mathrm{" + "x".repeat(2000) + "}\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitWidth <= 4096)
        verify(found[0].implicitHeight > 0)
        verify(found[0].implicitHeight <= 4096)
        item.destroy()
    }

    function test_deeply_nested_formula_is_bounded() {
        var latex = "\\sqrt{".repeat(200) + "x" + "}".repeat(200)
        var item = render("$$\n" + latex + "\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitWidth <= 4096)
        verify(found[0].implicitHeight > 0)
        verify(found[0].implicitHeight <= 4096)
        item.destroy()
    }

    function test_many_formulas_are_restored() {
        var markdown = ""
        for (var i = 0; i < 20; ++i)
            markdown += "$$\nx_" + i + "\n$$\n\n"
        var item = render(markdown)
        var found = []
        findMath(item, found)
        compare(found.length, 20)
        for (var j = 0; j < found.length; ++j) {
            verify(found[j].latex.indexOf("x_" + j) >= 0)
            verify(found[j].latex.indexOf("$$") < 0)
            verify(found[j].implicitWidth > 0)
        }
        item.destroy()
    }

    function test_math_does_not_display_delimiters() {
        var item = render("$$\na+b\n$$")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].latex.indexOf("$$") < 0)
        item.destroy()
    }

    function test_fenced_math_block_renders_as_formula() {
        var item = render("```math\n\\frac{1}{2}\n```")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].latex.indexOf("\\frac{1}{2}") >= 0)
        verify(found[0].error === "")
        verify(found[0].implicitWidth > 0)
        item.destroy()
    }

    function test_mathjax_compatibility_syntax_renders_cleanly() {
        var markdown = ""
            + "\\[ \\overbrace{1+2}^{n} = 3 \\]\n\n"
            + "\\[ \\underbrace{x+x}_{2x} = 2x \\]\n\n"
            + "\\[ \\begin{alignedat}{2} a&=b & c&=d \\\\ e&=f & g&=h \\end{alignedat} \\]\n\n"
            + "\\[ \\begin{smallmatrix}1&2\\\\3&4\\end{smallmatrix} \\]\n\n"
            + "\\[ \\begin{equation} a^2+b^2=c^2 \\tag{Pythagoras} \\end{equation} \\]\n\n"
            + "\\[ A \\xrightarrow{f} B \\]\n\n"
            + "\\[ \\left\\lVert x \\right\\rVert_2,\\quad \\left(a \\middle\\| b\\right) \\]\n\n"
            + "\\[ A \\subsetneq B \\]\n\n"
            + "\\[ \\frac{A}\n{B} \\]"
        var item = render(markdown)
        var found = []
        findMath(item, found)
        compare(found.length, 9)
        for (var i = 0; i < found.length; ++i) {
            verify(found[i].error === "")
            verify(found[i].implicitWidth > 0)
            verify(found[i].implicitHeight > 0)
        }
        item.destroy()
    }

    function test_macro_definitions_expand_and_persist() {
        var item = render("$$\n"
            + "\\newcommand{\\vect}[1]{\\mathbf{#1}}\n"
            + "\\newcommand{\\RR}{\\mathbb{R}}\n"
            + "\\DeclareMathOperator{\\argmax}{arg\\,max}\n"
            + "\\vect{x}\\in\\RR^n,\\quad \\argmax_{x}\\in\\RR f(x)\n"
            + "$$\n\n"
            + "Later \\(\\vect{z}\\in\\RR^3\\).")
        var paragraphs = item.tree.findAll("paragraph")
        verify(paragraphs.length >= 2)
        verify(paragraphs[0].soleMathFormula.indexOf("\\mathbf{x}\\in\\mathbb{R}^n") >= 0)
        verify(paragraphs[0].soleMathFormula.indexOf("\\operatorname{arg\\,max}") >= 0)
        verify(paragraphs[0].soleMathFormula.indexOf("\\newcommand") < 0)
        var inline = item.tree.findAll("math_inline")
        compare(inline.length, 1)
        compare(inline[0].content, "\\mathbf{z}\\in\\mathbb{R}^3")
        var found = []
        findMath(item, found)
        verify(found.length >= 1)
        verify(found[0].error === "")
        var texts = []
        collectText(item, texts)
        verify(texts.join("").indexOf("markdown-math://formula/") >= 0)
        item.destroy()
    }

    function test_mathml_block_converts_to_formula() {
        var markdown = "<math xmlns=\"http://www.w3.org/1998/Math/MathML\" display=\"block\">\n"
            + "  <mrow>\n"
            + "    <mi>f</mi><mo>(</mo><mi>x</mi><mo>)</mo><mo>=</mo>\n"
            + "    <msubsup><mo>∫</mo><mn>0</mn><mi>∞</mi></msubsup>\n"
            + "    <msup><mi>e</mi><mrow><mo>−</mo><mi>x</mi></mrow></msup>\n"
            + "    <mi>d</mi><mi>x</mi>\n"
            + "  </mrow>\n"
            + "</math>"
        var item = render(markdown)
        var blocks = item.tree.findAll("math_block")
        compare(blocks.length, 1)
        verify(blocks[0].content.indexOf("\\int") >= 0)
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].error === "")
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitHeight > 0)
        item.destroy()
    }

    function test_logical_symbols_arrows_colors_and_mathml_safety() {
        var item = render(
            "\\[ \\neg(P\\land Q) \\equiv \\neg P \\lor \\neg Q \\]\n\n"
            + "\\[ A \\xrightarrow{f} B \\]\n\n"
            + "\\[ \\color{red}{x} + \\color{blue}{y} = \\color{purple}{z}, q \\]\n\n"
            + "<math xmlns=\"http://www.w3.org/1998/Math/MathML\">\n"
            + "<mfrac><mrow><mi>a</mi></mrow><mrow><mi>b</mi></mrow></mfrac>\n"
            + "</math>\n")
        var found = []
        findMath(item, found)
        compare(found.length, 4)
        for (var i = 0; i < found.length; ++i) {
            verify(found[i].error === "")
            verify(found[i].implicitWidth > 0)
            verify(found[i].implicitHeight > 0)
        }
        item.destroy()

        var hostile = render("<math><!DOCTYPE x [<!ENTITY e \"boom\">]><mi>&e;</mi></math>")
        compare(hostile.tree.findAll("math_block").length, 0)
        hostile.destroy()
    }

    function test_invalid_environment_falls_back_and_continues() {
        var item = render("\\[\n\\begin{unknown-env}\n x +\n\\end{unknown-env}\n\\]\n\nAfter formula")
        var found = []
        findMath(item, found)
        verify(found.length > 0)
        verify(found[0].implicitWidth > 0)
        verify(found[0].implicitHeight > 0)
        var texts = []
        collectText(item, texts)
        verify(texts.join("").indexOf("After formula") >= 0)
        item.destroy()
    }
}
