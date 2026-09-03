<raw-html class="raw-html">
    <script>
        require("./raw-html.scss")

        upd() {
            this.root.innerHTML = this.opts.content && this.opts.content.replaceAll ? this.opts.content.replaceAll("{", "\\{") : this.opts.content
        }

        this.on('mount', this.upd)
        this.on('update', this.upd)
    </script>
</raw-html>
