<vis-download>
    <p>{_("chooseFileFormat")}</p>
    <div>
        <button type="button" 
                class="btn mr-4"
                onclick={exportPNG}>
            <i class="material-icons notranslate" aria-hidden="true">image</i> PNG
        </button>
        <button type="button" 
                class="btn mr-4"
                onclick={exportSVG}>
            <i class="material-icons notranslate" aria-hidden="true">code</i> SVG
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
            import ('libs/ske-viz/src/index.js').then(skeViz => {
                skeViz.exportPNG()
            })
        }

        exportSVG(e) {
            e.preventUpdate = true
            window.downloadSVG($("#ske-viz-opposite-0, #ske-viz-radial").first())
        }
    </script>
    <style>
        .btn i {
            vertical-align: bottom;
        }
    </style>
</vis-download>
