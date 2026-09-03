<tags-dialog class="tags-dialog">
    <div if={opts.wposlist.length}>
        <h5>{_("commonTags")}</h5>
        <div class="mb-2 grey-text">
            {_("cc.tagsHelpText")}
            <a href={opts.tagsetdoc} target="_blank" class="">{_("cc.allTags")}</a>
        </div>
        <table class="table material-table highligh" >
            <tr each={pos in opts.wposlist}>
                <td>
                    <button type="button"
                            class="button_reset tagLabelButton"
                            onclick={onTagClick}>{getLabel(pos)}</button>
                </td>
                <td class="right-align">
                    <button type="button"
                            class="button_reset tagValueButton"
                            onclick={onTagClick}>{pos.value}</button>
                    &nbsp;
                    <span class="btn btn-flat btn-floating btn-small" onclick={onCopyClick} role="button" tabindex="0" onkeydown={SkE.activateOnKey} aria-label={_("copy")}>
                        <i class="material-icons notranslate grey-text">file_copy</i>
                    </span>
                </td>
            </tr>
        </table>
    </div>

    <script>
        require("./tags-dialog.scss")

        onTagClick(evt){
            this.opts.onTagClick(evt.item.pos.value)
        }

        onCopyClick(evt){
            evt.stopPropagation()
            Dispatcher.trigger("closeDialog")
            copyToClipboard(evt.item.pos.value)
        }
    </script>
</tags-dialog>
