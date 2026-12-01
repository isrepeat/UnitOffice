#pragma once

namespace unitoffice::personaleventsbuilder::core::model {
    struct FormArea {
        int column;
        int row;
        int right;
        int bottom;

        bool Intersects(const FormArea& area) const noexcept {
            return this->column < area.right && area.column < this->right && this->row < area.bottom && area.row < this->bottom;
        }
    };
}