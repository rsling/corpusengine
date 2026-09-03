<vis-cloud-download>
    <p>{_("chooseFileFormat")}</p>
    <div>
        <button type="button" 
                class="btn mr-4"
                onclick={exportSVG}>
            <vis-icon class="download"></vis-icon> SVG
        </button>
        <button type="button" 
                class="btn mr-4"
                onclick={exportPNG}>
            <vis-icon class="download"></vis-icon> PNG
        </button>
        <button type="button" 
                class="btn mr-4" 
                onclick={pdf_print}>
            <i class="ske-icons skeico_pdf"></i> PDF
        </button>
    </div>

    <script>
        pdf_print() {
            window.print()
        }

        exportPNG(e) {
            e.preventUpdate = true

            let url = this.createSVG()
            let img = new Image()
            img.onload = () => {
                let canvas = document.createElement('canvas')
                canvas.width = 1000  // Match SVG width
                canvas.height = 600 // Match SVG height
                let ctx = canvas.getContext('2d')
                ctx.fillStyle = "#fff" // Background color
                ctx.fillRect(0, 0, canvas.width, canvas.height)
                ctx.drawImage(img, 0, 0)

                // Create PNG from canvas
                canvas.toBlob(function(blob) {
                    let link = document.createElement('a')
                    link.href = URL.createObjectURL(blob)
                    link.download = 'SkE-wordcloud.png'
                    link.click()
                }, 'image/png')

                URL.revokeObjectURL(url)
            }
            img.src = url
    }

        exportSVG(e) {
            e.preventUpdate = true

            let url = this.createSVG()

            // Create download link
            let link = document.createElement("a")
            link.href = url
            link.download = "SkE-wordcloud.svg"
            link.style.display = "none"
            document.body.appendChild(link)
            link.click()
            document.body.removeChild(link)
            URL.revokeObjectURL(url)
        }

        createSVG(){
            let svgNS = "http://www.w3.org/2000/svg"

            // Create the SVG element
            let svg = document.createElementNS(svgNS, "svg")
            svg.setAttribute("width", "1000")
            svg.setAttribute("height", "600")
            svg.setAttribute("viewbox", "0 0 1010 610")

            // Create style element for inline CSS in SVG
            let style = document.createElementNS(svgNS, "style")
            let cssText = ".jqcloud{font:14px Helvetica,Arial,sans-serif;line-height:normal;overflow:visible;position:relative}.jqcloud-word.w1{fill:#aab5f0;font-size:100%}.jqcloud-word.w2{fill:#9ce;font-size:150%}.jqcloud-word.w3{fill:#a0ddff;font-size:200%}.jqcloud-word.w4{fill:#90c5f0;font-size:250%}.jqcloud-word.w5{fill:#90a0dd;font-size:300%}.jqcloud-word.w6{fill:#90c5f0;font-size:350%}.jqcloud-word.w7{fill:#39d;font-size:400%}.jqcloud-word.w8{fill:#0cf;font-size:450%}.jqcloud-word.w9{fill:#0cf;font-size:500%}.jqcloud-word.w10{fill:#0cf;font-size:550%}.jqcloud-word a{fill:inherit;font-size:inherit;text-decoration:none}.jqcloud-word a:hover{fill:#0cf}"
            style.textContent = cssText
            svg.appendChild(style)

            // Add container
            let container = document.createElementNS(svgNS, "g")
            container.setAttribute("class", "jqcloud")
            container.setAttribute("transform", "translate(10, 50)")
            svg.appendChild(container)

            // Select all word spans within your word cloud
            let words = document.querySelectorAll(".cloud span")

            words.forEach(word => {
                let text = document.createElementNS(svgNS, "text")
                let bbox = text.getBBox()
                text.textContent = word.textContent
                text.setAttribute("x", word.style.left.replace("px", "") - bbox.width / 2)
                text.setAttribute("y", word.style.top.replace("px", "") - bbox.height / 2)
                text.setAttribute("dominant-baseline", "hanging")
                text.setAttribute("class", word.className)
                container.appendChild(text)
            })

            // Convert SVG to data URL for download
            let serializer = new XMLSerializer()
            let svgBlob = new Blob([serializer.serializeToString(svg)], { type: "image/svg+xml;charset=utf-8" })
            return url = URL.createObjectURL(svgBlob)
        }
    </script>
</vis-cloud-download>
