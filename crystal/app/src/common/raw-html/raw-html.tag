<raw-html class="raw-html">
    <script>
        require("./raw-html.scss")

        upd() {
            this.root.innerHTML = opts.content && opts.content.replaceAll ? opts.content.replaceAll("{", "\\{") : opts.content
        }
        this.upd()

        this.on('update', this.upd)
    </script>
</raw-html>
