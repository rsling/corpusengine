<ca-add-content class="ca-add-content">
    <screen-overlay event-name="BOOTCAT_STARTING"></screen-overlay>
    <div if={!section} class="dataSource">
        <button type="button" id="btnWeb"
                class="button_reset create_ca_icons cardBtn card-panel {disabled: isDisabled || !data.tagset || !data.tagset.has_pipeline}"
                onclick={showSection.bind(this, "webbootcat")}>
            <i class="material-icons notranslate" aria-hidden="true">language</i>
            <div class="title">{_("ca.dataFromWeb")}</div>
            <div class="desc">{_("ca.dataFromWebDesc")}</div>
        </button>
         <button type="button" id="btnFiles"
                class="button_reset create_ca_icons cardBtn card-panel {disabled: isDisabled}"
                onclick={showSection.bind(this, "ownTexts")}>
            <i class="material-icons notranslate" aria-hidden="true">cloud_upload</i>
            <div class="title">{_("ca.ownData")}</div>
            <div class="desc">{_("ca.ownDataDesc")}</div>
        </button>
    </div>

    <div style="max-width: 800px; margin: auto;">
        <div if={section == "webbootcat" || section == "ownTexts"}>

            <button type="button" if={section == "ownTexts"} class="button_reset plainTextToggle link right" onclick={onPlainTextToggleClick}>
                {_(showPlainText ? "ca.orUploadFiles" : "ca.orPasteText")}
            </button>
            <div class="h5-styles backTitle">
                <button type="button" class="button_reset" onclick={showSection.bind(this, null)}>
                    <span class="btn btn-floating btn-flat">
                        <i class="material-icons notranslate grey-text" aria-hidden="true">arrow_back</i>
                    </span>
                    <span class="title">
                        {_(section == "webbootcat" ? "ca.fromWeb" : (showPlainText ? "ca.pasteText" : "ca.fromFiles"))}
                    </span>
                </button>
            </div>
            <ca-web-bootcat if={section == "webbootcat"}
                    corpus={corpus}
                    on-cancel={showSection.bind(this, null)}></ca-web-bootcat>
            <virtual if={section == "ownTexts"} >
                <virtual if={!showPlainText}>
                    <ui-uploader class="card-panel"
                            ref="uploader"
                            on-add={onFilesAdd}
                            max-files=100
                            max-file-size=500
                            accept=".csv, .doc, .docx, .htm, .html, .ods, .pdf, .tar.bz2, .tar.gz, .tei, .tgz, .tmx, .txt, .vert, .xlf, .xliff, {corpus.aligned.length ? ".xls," : ""} .xml, .zip" style="display: block;"></ui-uploader>
                    <div class="caSupportedFormats">
                        {_("ca.supportedFormats")}
                        .csv, .doc, .docx, .htm, .html, .ods, .pdf, .tar.bz2, .tar.gz, .tei, .tgz, .tmx, .txt, .vert, .xlf, .xliff, {corpus.aligned.length ? ".xls," : ""} .xml, .zip
                    </div>
                    <div class="left">
                        <button type="button" onclick={showLegalDialog} class="button_reset link">
                            <i class="material-icons notranslate" style="position: relative; top: 5px;" aria-hidden="true">help</i>
                            {_("ca.dataPrivacy")}
                        </button>
                    </div>
                </virtual>
                <div if={showPlainText} class="plainText card-panel">
                    <ui-textarea
                        ref="plainText"
                        name="plaintext"
                        placeholder={_("ca.pasteTextHere")}></ui-textarea>
                    <div class="center-align">
                        <button type="button" id="btnUpload" class="btn" onclick={onPlainTextUploadClick}>{_("upload")}</button>
                    </div>
                </div>
                <div class="clearfix"></div>
                <div class="center-align">
                    <br>
                    <button type="button" id="btnWebBootCaTCancel" class="btn btn-flat" onclick={showSection.bind(this, null)}>
                        {_("cancel")}
                    </button>
                </div>
            <virtual>
        </div>
    </div>

    <ca-browser corpus={corpus} empty-desc={_("ca.addCorpusContent")}></ca-browser>

    <script>
        require("./ca-add-content.scss")
        require("./ca-web-bootcat.tag")
        require("./ca-browser.tag")
        const {CAStore} = require("./castore.js")

        this.section = null
        this.corpus = CAStore.corpus || {}
        this.data = CAStore.data
        this.showPlainText = false


        onFilesAdd(files){
            if(files.length >= 30){
                Dispatcher.trigger("openDialog", {
                    title: _("tooMuchFiles"),
                    small: true,
                    showCloseButton: false,
                    content: _("tooMuchFilesDialog", ["<br><br>"]),
                    buttons: [{
                        label: _("uploadAnyway"),
                        onClick: function(dialog, modal) {
                            CAStore.uploadFiles(this.corpus.id, files)
                            this.showSection(null)
                            modal.close()
                        }.bind(this)
                    }, {
                        label: _("willCreateZip"),
                        class: "btn-primary",
                        onClick: function(dialog, modal){
                            this.refs.uploader.onComplete()
                            modal.close()
                        }.bind(this)
                    }]
                })
            } else {
                CAStore.uploadFiles(this.corpus.id, files)
                this.showSection(null)
            }
        }

        updateAttributes(){
            this.hasFilesets = !!this.data.filesets.length
            this.allFilesetsReady = CAStore.allFilesetsReady()
            this.isDisabled = !this.allFilesetsReady && this.data.compileWhenFinished
        }
        this.updateAttributes()

        showSection(section){
            this.section = section
            this.update()
            this.callOnValidChange()
        }

        showLegalDialog(){
            let dialogText = "<p><b>" + _("ca.dataPrivacyLegal1") + "</b><br />"
                + _("ca.dataPrivacyLegal2") + "<br /><br /><b>"
                + _("ca.dataPrivacyCopy1") + "</b><br />"
                + _("ca.dataPrivacyCopy2") + "</p>"
            Dispatcher.trigger("openDialog", {
                content: dialogText,
                title: _("ca.dataPrivacy"),
                type: "info",
                small: true
            })
        }

        onFilesetsChanged(){
            if(this.hasFilesets != !!this.data.filesets.length || this.allFilesetsReady != CAStore.allFilesetsReady()){
                this.update()
                this.callOnValidChange()
            }
        }

        onPlainTextUploadClick(){
            CAStore.uploadPlainText(this.corpus.id, this.refs.plainText.getValue())
            this.showSection(null)
        }

        onPlainTextToggleClick(){
            this.showPlainText = !this.showPlainText
        }

        callOnValidChange(){
            let isValid = this.section === null && this.hasFilesets && this.allFilesetsReady && CAStore.getTotalWordCount()
            if(this.isValid != isValid){
                this.isValid = isValid
                this.opts.onValidChange(isValid)
            }
        }

        this.on("update", this.updateAttributes)

        onWBCStarted(){
            this.showSection(null)
        }

        this.on("mount", () => {
            CAStore.on("webBotCaTStarted", this.onWBCStarted)
            CAStore.on("filesetsChanged", this.onFilesetsChanged)
            CAStore.on("actualTagsetLoaded", this.update)
        })

        this.on("unmount", () => {
            CAStore.off("webBotCaTStarted", this.onWBCStarted)
            CAStore.off("filesetsChanged", this.onFilesetsChanged)
            CAStore.off("actualTagsetLoaded", this.update)

        })
    </script>
</ca-add-content>
